// Crash reports: when the game ends in a crash, LuzHook leaves a folder in mods\Luz\crash that says where it
// crashed and who was running, so Luz can show it at the next start and name the mod that most likely did it.
//
// - While the game runs: which plugin's script is running, and the last 64 natives plugins called (crashNote,
//   from nativeCall; a few stores, no locks). Every 10 s the same goes to crash\breadcrumbs.txt.
// - An unhandled exception: crash\<time>\report.txt (the exception, the module it is in and the offset, the plugin
//   whose script ran, the last natives with their names, the plugins), minidump.dmp, LuzHook.log and the settings;
//   crash\last.txt points to it. The game's own handler (or the layer's) runs after us, as before.
// - A game that ended without either a report or a clean exit (killed, a fail-fast that skips every handler): the
//   next start keeps the old LuzHook.log and breadcrumbs.txt in crash\<time>-no-report\ before the log is begun
//   again.
//
// Luz reads crash\last.txt through getLastCrash and marks it seen with ackLastCrash.
#define LUZHOOK_BUILDING
#include <windows.h>

#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <string>
#include <vector>

#include "core.h"
#include "../sdk/inc/main.h"

namespace {

std::wstring g_dir;  // mods\Luz\crash
std::wstring g_home;
std::wstring g_sessionStart;  // this session's start, yyyyMMdd-HHmmss

struct Crumb {
    uint64_t id;
    HMODULE module;
    ULONGLONG at;
};
constexpr int kCrumbs = 64;
Crumb g_crumbs[kCrumbs];
std::atomic<unsigned> g_crumbNext{0};
std::atomic<HMODULE> g_running{nullptr};  // the plugin whose script runs now
std::atomic<bool> g_reported{false};
LPTOP_LEVEL_EXCEPTION_FILTER g_previous;
std::wstring (*g_pluginList)();

std::wstring stamp(const SYSTEMTIME& t) {
    wchar_t b[32];
    swprintf_s(b, L"%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return b;
}

std::wstring nowStamp() {
    SYSTEMTIME t;
    GetLocalTime(&t);
    return stamp(t);
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

bool writeFile(const std::wstring& path, const std::string& text) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0;
    BOOL ok = WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &n, nullptr);
    CloseHandle(f);
    return ok && n == text.size();
}

std::string readFile(const std::wstring& path) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER size{};
    GetFileSizeEx(f, &size);
    std::string s(static_cast<size_t>(std::min<LONGLONG>(size.QuadPart, 8 << 20)), '\0');
    DWORD n = 0;
    if (!s.empty()) ReadFile(f, s.data(), static_cast<DWORD>(s.size()), &n, nullptr);
    CloseHandle(f);
    s.resize(n);
    return s;
}

// "key=value" from a small file of such lines.
std::string field(const std::string& text, const char* key) {
    const std::string k = std::string(key) + "=";
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        if (text.compare(at, k.size(), k) == 0) {
            std::string v = text.substr(at + k.size(), end - at - k.size());
            while (!v.empty() && (v.back() == '\r' || v.back() == ' ')) v.pop_back();
            return v;
        }
        at = end + 1;
    }
    return {};
}

// The module ADDRESS is in, as "name+0xOFFSET", and its full path.
std::string whereIs(const void* address, std::wstring* path = nullptr, HMODULE* module = nullptr) {
    HMODULE m = nullptr;
    char b[400];
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            static_cast<LPCWSTR>(address), &m) ||
        !m) {
        snprintf(b, sizeof(b), "%p (in no module)", address);
        return b;
    }
    wchar_t p[MAX_PATH] = L"";
    GetModuleFileNameW(m, p, MAX_PATH);
    if (path) *path = p;
    if (module) *module = m;
    const wchar_t* name = wcsrchr(p, L'\\');
    snprintf(b, sizeof(b), "%s+0x%llX", narrow(name ? name + 1 : p).c_str(),
             static_cast<unsigned long long>(static_cast<const uint8_t*>(address) - reinterpret_cast<uint8_t*>(m)));
    return b;
}

std::string moduleName(HMODULE m) {
    if (!m) return "-";
    wchar_t p[MAX_PATH] = L"";
    GetModuleFileNameW(m, p, MAX_PATH);
    const wchar_t* name = wcsrchr(p, L'\\');
    return narrow(name ? name + 1 : p);
}

const char* codeName(DWORD code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION: return "access violation";
    case EXCEPTION_STACK_OVERFLOW: return "stack overflow";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "illegal instruction";
    case EXCEPTION_PRIV_INSTRUCTION: return "privileged instruction";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "division by zero";
    case EXCEPTION_IN_PAGE_ERROR: return "in-page error";
    case 0xC0000409: return "stack buffer overrun / fail-fast";
    case 0xE06D7363: return "C++ exception";
    case 0x80000003: return "breakpoint";
    default: return "exception";
    }
}

std::string crumbsText() {
    std::string out;
    const unsigned next = g_crumbNext.load();
    const unsigned n = next < kCrumbs ? next : kCrumbs;
    const ULONGLONG now = GetTickCount64();
    for (unsigned i = 0; i < n; i++) {
        const Crumb c = g_crumbs[(next - 1 - i) % kCrumbs];
        const NativeInfo* info = nativeInfo(c.id);
        char b[256];
        snprintf(b, sizeof(b), "  %6.2f s ago  %-28s 0x%016llX %s\n", (now - c.at) / 1000.0, moduleName(c.module).c_str(),
                 static_cast<unsigned long long>(c.id), info ? info->name : "?");
        out += b;
    }
    return out.empty() ? "  (none)\n" : out;
}

void copyIfThere(const std::wstring& from, const std::wstring& to) { CopyFileW(from.c_str(), to.c_str(), FALSE); }

// Keeps the newest KEEP report folders.
void prune(size_t keep) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((g_dir + L"\\2*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    std::vector<std::wstring> dirs;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) dirs.push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (dirs.size() <= keep) return;
    std::sort(dirs.begin(), dirs.end());
    for (size_t i = 0; i + keep < dirs.size(); i++) {
        const std::wstring d = g_dir + L"\\" + dirs[i];
        WIN32_FIND_DATAW f2;
        HANDLE h2 = FindFirstFileW((d + L"\\*").c_str(), &f2);
        if (h2 != INVALID_HANDLE_VALUE) {
            do {
                if (!(f2.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) DeleteFileW((d + L"\\" + f2.cFileName).c_str());
            } while (FindNextFileW(h2, &f2));
            FindClose(h2);
        }
        RemoveDirectoryW(d.c_str());
    }
}

void writeLast(const std::wstring& folder, const std::string& summary, const std::string& suspect, const std::string& kind) {
    std::string t = "folder=" + narrow(folder) + "\nkind=" + kind + "\nsummary=" + summary + "\nsuspect=" + suspect +
                    "\nseen=0\n";
    writeFile(g_dir + L"\\last.txt", t);
}

void writeReport(EXCEPTION_POINTERS* ep) {
    if (g_reported.exchange(true)) return;
    const std::wstring name = nowStamp();
    const std::wstring folder = g_dir + L"\\" + name;
    CreateDirectoryW(g_dir.c_str(), nullptr);
    CreateDirectoryW(folder.c_str(), nullptr);
    const DWORD code = ep->ExceptionRecord->ExceptionCode;
    std::wstring modPath;
    HMODULE mod = nullptr;
    const std::string where = whereIs(ep->ExceptionRecord->ExceptionAddress, &modPath, &mod);
    const HMODULE running = g_running.load();

    // Who most likely did it: the module it crashed in, if that is a plugin or LuzHook; else the plugin whose script
    // was running (it may have passed the game something bad).
    std::string suspect;
    const std::wstring home = g_home + L"\\";
    if (!modPath.empty() && _wcsnicmp(modPath.c_str(), home.c_str(), home.size()) == 0) suspect = moduleName(mod);
    else if (mod == GetModuleHandleW(L"LuzHook.dll")) suspect = "LuzHook.dll";
    else if (running) suspect = moduleName(running);

    char head[1024];
    snprintf(head, sizeof(head),
             "LuzHook crash report\n"
             "time:      %s\n"
             "session:   started %s\n"
             "exception: 0x%08lX (%s)\n"
             "where:     %s\n"
             "thread:    %lu\n",
             narrow(name).c_str(), narrow(g_sessionStart).c_str(), code, codeName(code), where.c_str(),
             GetCurrentThreadId());
    std::string r = head;
    if (code == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2) {
        const ULONG_PTR op = ep->ExceptionRecord->ExceptionInformation[0];
        snprintf(head, sizeof(head), "access:    %s 0x%llX\n", op == 0 ? "read of" : op == 1 ? "write to" : "execute at",
                 static_cast<unsigned long long>(ep->ExceptionRecord->ExceptionInformation[1]));
        r += head;
    }
    r += "script:    " + (running ? moduleName(running) + " (its script was running)" : std::string("none of the plugins' was running")) + "\n";
    r += "suspect:   " + (suspect.empty() ? std::string("none found: the game or its layer") : suspect) + "\n";
    if (const CONTEXT* c = ep->ContextRecord) {
        snprintf(head, sizeof(head),
                 "\nregisters:\n  rip %016llX  rsp %016llX  rbp %016llX\n  rax %016llX  rbx %016llX  rcx %016llX\n"
                 "  rdx %016llX  rsi %016llX  rdi %016llX\n  r8  %016llX  r9  %016llX  r10 %016llX\n",
                 c->Rip, c->Rsp, c->Rbp, c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi, c->R8, c->R9, c->R10);
        r += head;
        // Return addresses on the stack that fall in a module: a rough call stack without symbols.
        r += "\nstack (return addresses in modules, nearest first):\n";
        const auto* sp = reinterpret_cast<const ULONG_PTR*>(c->Rsp);
        int shown = 0;
        for (int i = 0; i < 512 && shown < 24; i++) {
            ULONG_PTR v = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), sp + i, &v, sizeof(v), nullptr)) break;
            HMODULE m = nullptr;
            if (v > 0x10000 && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                                   reinterpret_cast<LPCWSTR>(v), &m) && m) {
                r += "  " + whereIs(reinterpret_cast<void*>(v)) + "\n";
                shown++;
            }
        }
    }
    r += "\nlast natives called by plugins (newest first):\n" + crumbsText();
    r += "\nplugins:\n" + (g_pluginList ? narrow(g_pluginList()) : std::string("  ?\n"));
    writeFile(folder + L"\\report.txt", r);

    HANDLE dump = CreateFileW((folder + L"\\minidump.dmp").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (dump != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION mei{GetCurrentThreadId(), ep, FALSE};
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), dump,
                          static_cast<MINIDUMP_TYPE>(MiniDumpWithThreadInfo | MiniDumpWithIndirectlyReferencedMemory |
                                                     MiniDumpScanMemory),
                          &mei, nullptr, nullptr);
        CloseHandle(dump);
    }
    copyIfThere(g_home + L"\\LuzHook.log", folder + L"\\LuzHook.log");
    for (const wchar_t* ini : {L"LuzHook.ini", L"Luz.ini", L"LuzMenu.ini", L"session.txt"})
        copyIfThere(g_home + L"\\settings\\" + ini, folder + L"\\" + ini);
    char summary[300];
    snprintf(summary, sizeof(summary), "0x%08lX %s in %s", code, codeName(code), where.c_str());
    writeLast(folder, summary, suspect, "crash");
    writeFile(g_dir + L"\\session.txt", "state=crashed\nstart=" + narrow(g_sessionStart) + "\n");
    lhLog("CRASH: %s; report in %ls", summary, folder.c_str());
    prune(10);
}

LONG WINAPI onUnhandled(EXCEPTION_POINTERS* ep) {
    writeReport(ep);
    return g_previous ? g_previous(ep) : EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

void crashNote(uint64_t id) {
    const unsigned i = g_crumbNext.fetch_add(1);
    g_crumbs[i % kCrumbs] = {id, g_running.load(), GetTickCount64()};
}

void crashScript(HMODULE module) { g_running = module; }

void crashBegin(const std::wstring& home) {
    g_home = home;
    g_dir = home + L"\\crash";
    CreateDirectoryW(g_dir.c_str(), nullptr);
    g_sessionStart = nowStamp();
    // The last session: neither ended nor reported means it died where no handler ran. Keep its log before this
    // session begins the log again.
    const std::string last = readFile(g_dir + L"\\session.txt");
    if (field(last, "state") == "running") {
        const std::string start = field(last, "start");
        const std::wstring folder = g_dir + L"\\" + std::wstring(start.begin(), start.end()) + L"-no-report";
        CreateDirectoryW(folder.c_str(), nullptr);
        copyIfThere(home + L"\\LuzHook.log", folder + L"\\LuzHook.log");
        copyIfThere(g_dir + L"\\breadcrumbs.txt", folder + L"\\breadcrumbs.txt");
        const std::string crumbs = readFile(g_dir + L"\\breadcrumbs.txt");
        writeLast(folder, "the game ended without a clean exit and without a crash report (killed, or a crash no handler saw)",
                  field(crumbs, "script"), "no-report");
        prune(10);
    }
    writeFile(g_dir + L"\\session.txt", "state=running\nstart=" + narrow(g_sessionStart) + "\n");
}

void crashStart(std::wstring (*pluginList)()) {
    g_pluginList = pluginList;
    LPTOP_LEVEL_EXCEPTION_FILTER prev = SetUnhandledExceptionFilter(onUnhandled);
    if (prev != onUnhandled) g_previous = prev;
}

void crashTick() {
    // A layer or the game may set its own filter later: ours goes first again, theirs after it.
    LPTOP_LEVEL_EXCEPTION_FILTER prev = SetUnhandledExceptionFilter(onUnhandled);
    if (prev && prev != onUnhandled) g_previous = prev;
    std::string b = "script=" + moduleName(g_running.load()) + "\nat=" + narrow(nowStamp()) + "\nlast natives:\n" + crumbsText();
    writeFile(g_dir + L"\\breadcrumbs.txt", b);
}

void crashEnd() {
    if (!g_reported && !g_dir.empty())
        writeFile(g_dir + L"\\session.txt", "state=ended\nstart=" + narrow(g_sessionStart) + "\n");
}

LH_API int getLastCrash(char* out, int cap) {
    if (g_dir.empty()) return 0;
    const std::string t = readFile(g_dir + L"\\last.txt");
    if (t.empty() || field(t, "seen") != "0") return 0;
    const std::string s = "kind=" + field(t, "kind") + "\nsummary=" + field(t, "summary") + "\nsuspect=" +
                          field(t, "suspect") + "\nfolder=" + field(t, "folder") + "\n";
    if (out && cap > 0) {
        const int n = std::min(cap - 1, static_cast<int>(s.size()));
        memcpy(out, s.data(), n);
        out[n] = '\0';
    }
    return static_cast<int>(s.size());
}

LH_API void ackLastCrash() {
    if (g_dir.empty()) return;
    std::string t = readFile(g_dir + L"\\last.txt");
    const size_t at = t.find("seen=0");
    if (at == std::string::npos) return;
    t.replace(at, 6, "seen=1");
    writeFile(g_dir + L"\\last.txt", t);
}

// Tests: a report as for an unhandled exception, without one.
void crashReportForTest(EXCEPTION_POINTERS* ep) {
    g_reported = false;
    writeReport(ep);
}
