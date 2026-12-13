#include "game_bridge.h"

#include <windows.h>
#include <tlhelp32.h>

#include <filesystem>

namespace luz::inst {
namespace {

uint32_t findVodkaPid() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    uint32_t pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"vodka.exe") == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

struct EnumCtx {
    DWORD pid;
    HWND best;
};

BOOL CALLBACK findWindowForPid(HWND hwnd, LPARAM lp) {
    auto* ctx = reinterpret_cast<EnumCtx*>(lp);
    DWORD wpid = 0;
    GetWindowThreadProcessId(hwnd, &wpid);
    if (wpid != ctx->pid || !IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;
    RECT rc{};
    if (GetWindowRect(hwnd, &rc) && (rc.right - rc.left) >= 320 && (rc.bottom - rc.top) >= 240) {
        ctx->best = hwnd;
        return FALSE;
    }
    return TRUE;
}

HWND findMainWindow(uint32_t pid) {
    if (!pid) return nullptr;
    EnumCtx ctx{pid, nullptr};
    EnumWindows(findWindowForPid, reinterpret_cast<LPARAM>(&ctx));
    return ctx.best;
}

}  // namespace

LiveGame findLiveGame(const std::wstring& modsDir, uint32_t hintPid) {
    LiveGame g;
    if (!modsDir.empty()) {
        RuntimeSession rs;
        if (readRuntimeSession(modsDir + L"\\Luz", rs) && isProcessAlive(rs.pid)) {
            if (hintPid == 0 || rs.pid == hintPid) {
                g.running = true;
                g.pid = rs.pid;
                g.hwnd = rs.hwnd;
                g.hasSession = true;
                g.session = std::move(rs);
            }
        }
    }
    if (!g.running && hintPid && isProcessAlive(hintPid)) {
        g.running = true;
        g.pid = hintPid;
    }
    if (!g.running) {
        const uint32_t vpid = findVodkaPid();
        if (vpid && isProcessAlive(vpid)) {
            g.running = true;
            g.pid = vpid;
        }
    }
    if (g.running && g.hwnd == 0) {
        g.hwnd = reinterpret_cast<uint64_t>(findMainWindow(g.pid));
    }
    return g;
}

bool triggerHotReload(const LiveGame& game, const std::wstring& modsDir) {
    bool signaled = false;
    if (game.running && game.pid) {
        std::wstring evName = (game.hasSession && !game.session.reloadEvent.empty())
                                  ? utf8ToWide(game.session.reloadEvent)
                                  : (L"Local\\LuzHook_Reload_" + std::to_wstring(game.pid));
        HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, evName.c_str());
        if (ev) {
            signaled = SetEvent(ev) != FALSE;
            CloseHandle(ev);
        }
    }
    // Always also drop the fallback marker file if modsDir is known (LuzHook deletes it on tick).
    if (!modsDir.empty()) {
        const std::wstring marker = modsDir + L"\\Luz\\settings\\.reload-request";
        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::path(marker).parent_path(), ec);
        HANDLE h = CreateFileW(marker.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            const char msg[] = "reload\n";
            DWORD wrote = 0;
            WriteFile(h, msg, sizeof(msg) - 1, &wrote, nullptr);
            CloseHandle(h);
            signaled = true;
        }
    }
    return signaled;
}

bool focusGameWindow(const LiveGame& game) {
    HWND wnd = reinterpret_cast<HWND>(static_cast<uintptr_t>(game.hwnd));
    if ((!wnd || !IsWindow(wnd)) && game.pid) wnd = findMainWindow(game.pid);
    if (!wnd || !IsWindow(wnd)) return false;
    if (IsIconic(wnd)) ShowWindow(wnd, SW_RESTORE);
    else ShowWindow(wnd, SW_SHOW);
    AllowSetForegroundWindow(game.pid ? game.pid : ASFW_ANY);
    SetForegroundWindow(wnd);
    BringWindowToTop(wnd);
    return true;
}

bool requestCleanExitAndWait(const LiveGame& game, uint32_t timeoutMs) {
    if (!game.running || !game.pid) return true;
    HANDLE proc = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, game.pid);
    if (!proc) return !isProcessAlive(game.pid);

    bool sent = false;
    std::wstring evName = (game.hasSession && !game.session.exitEvent.empty())
                              ? utf8ToWide(game.session.exitEvent)
                              : (L"Local\\LuzHook_CleanExit_" + std::to_wstring(game.pid));
    HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, evName.c_str());
    if (ev) {
        sent = SetEvent(ev) != FALSE;
        CloseHandle(ev);
    }

    HWND wnd = reinterpret_cast<HWND>(static_cast<uintptr_t>(game.hwnd));
    if (!wnd || !IsWindow(wnd)) wnd = findMainWindow(game.pid);
    if (!sent && wnd && IsWindow(wnd)) {
        PostMessageW(wnd, WM_CLOSE, 0, 0);
    }

    const DWORD waitRes = WaitForSingleObject(proc, timeoutMs);
    CloseHandle(proc);
    return waitRes == WAIT_OBJECT_0;
}

bool relaunchGame(const LiveGame& previous, const DetectedSetup& setup, std::string* err) {
    if (previous.hasSession && !previous.session.commandLine.empty()) {
        std::wstring cmd = utf8ToWide(previous.session.commandLine);
        const std::wstring cwd = utf8ToWide(previous.session.workingDir);
        const std::wstring exe = utf8ToWide(previous.session.exePath);
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        if (CreateProcessW(exe.empty() ? nullptr : exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                           cwd.empty() ? nullptr : cwd.c_str(), &si, &pi)) {
            AllowSetForegroundWindow(pi.dwProcessId);
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return true;
        }
    }
    return launchGame(setup, err);
}

bool launchGame(const DetectedSetup& setup, std::string* err) {
    if (setup.vodkaFound && !setup.vodkaExe.empty() && setup.gameFound && !setup.gameExe.empty()) {
        std::wstring cmd = L"\"" + setup.vodkaExe + L"\" run \"" + setup.gameExe + L"\" --execute";
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        if (CreateProcessW(setup.vodkaExe.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                           setup.runnerDir.empty() ? nullptr : setup.runnerDir.c_str(), &si, &pi)) {
            AllowSetForegroundWindow(pi.dwProcessId);
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return true;
        }
    }
    if (!setup.americasLauncherExe.empty()) {
        std::wstring cmd = L"\"" + setup.americasLauncherExe + L"\"";
        const size_t cut = setup.americasLauncherExe.find_last_of(L"\\/");
        const std::wstring dir = cut == std::wstring::npos ? L"" : setup.americasLauncherExe.substr(0, cut);
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        if (CreateProcessW(setup.americasLauncherExe.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                           dir.empty() ? nullptr : dir.c_str(), &si, &pi)) {
            AllowSetForegroundWindow(pi.dwProcessId);
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return true;
        }
    }
    if (err) *err = "Could not launch VODKA (check VODKA and GTA VI paths)";
    return false;
}

}  // namespace luz::inst
