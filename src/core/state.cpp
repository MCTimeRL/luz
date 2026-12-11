#include "core/state.h"

#include <windows.h>

#include <cstdlib>
#include <string>

namespace luz {
namespace {

std::string utf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::vector<std::string> lines(const std::wstring& file) {
    std::vector<std::string> out;
    HANDLE f = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return out;
    LARGE_INTEGER size{};
    std::string body;
    if (GetFileSizeEx(f, &size) && size.QuadPart < (1 << 20)) {
        body.resize(static_cast<size_t>(size.QuadPart));
        DWORD got = 0;
        if (!ReadFile(f, body.data(), static_cast<DWORD>(body.size()), &got, nullptr)) body.clear();
        body.resize(got);
    }
    CloseHandle(f);
    size_t at = 0;
    while (at < body.size()) {
        size_t end = body.find('\n', at);
        std::string line = body.substr(at, end == std::string::npos ? std::string::npos : end - at);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) out.push_back(line);
        if (end == std::string::npos) break;
        at = end + 1;
    }
    return out;
}

bool writeLines(const std::wstring& file, const std::vector<std::string>& ls) {
    size_t cut = file.find_last_of(L'\\');
    if (cut != std::wstring::npos) CreateDirectoryW(file.substr(0, cut).c_str(), nullptr);
    std::string body;
    for (const auto& l : ls) body += l + "\r\n";
    std::wstring tmp = file + L".tmp";
    HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    bool ok = WriteFile(f, body.data(), static_cast<DWORD>(body.size()), &wrote, nullptr) && wrote == body.size();
    CloseHandle(f);
    if (!ok || !MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

// Fields separated by '|', with '|' and '\' escaped by '\'.
std::string esc(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '|' || c == '\\') o += '\\';
        o += c;
    }
    return o;
}

std::vector<std::string> fields(const std::string& s) {
    std::vector<std::string> out(1);
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\' && i + 1 < s.size()) out.back() += s[++i];
        else if (s[i] == '|') out.emplace_back();
        else out.back() += s[i];
    }
    return out;
}

bool alive(DWORD pid) {
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return false;
    DWORD code = 0;
    bool running = GetExitCodeProcess(p, &code) && code == STILL_ACTIVE;
    CloseHandle(p);
    return running;
}

}  // namespace

std::vector<Profile> loadProfiles(const std::wstring& file) {
    std::vector<Profile> out;
    for (const std::string& l : lines(file)) {
        size_t eq = l.find('=');
        if (eq == std::string::npos || eq == 0) continue;
        Profile p;
        p.name = wide(l.substr(0, eq));
        std::string rest = l.substr(eq + 1);
        size_t at = 0;
        while (at <= rest.size()) {
            size_t c = rest.find(',', at);
            std::string item = rest.substr(at, c == std::string::npos ? std::string::npos : c - at);
            if (!item.empty()) p.on.push_back(wide(item));
            if (c == std::string::npos) break;
            at = c + 1;
        }
        out.push_back(std::move(p));
    }
    return out;
}

bool saveProfiles(const std::wstring& file, const std::vector<Profile>& profiles) {
    std::vector<std::string> ls;
    for (const Profile& p : profiles) {
        std::string l = utf8(p.name) + "=";
        for (size_t i = 0; i < p.on.size(); i++) l += (i ? "," : "") + utf8(p.on[i]);
        ls.push_back(l);
    }
    return writeLines(file, ls);
}

void beginSession(const std::wstring& file, std::vector<Change>* crashed) {
    DWORD pid = 0;
    bool running = false;
    std::vector<Change> changes;
    for (const std::string& l : lines(file)) {
        if (l.rfind("pid=", 0) == 0) pid = static_cast<DWORD>(strtoul(l.c_str() + 4, nullptr, 10));
        else if (l == "running=1") running = true;
        else if (l.rfind("change=", 0) == 0) {
            auto f = fields(l.substr(7));
            if (f.size() == 4) changes.push_back({wide(f[0]), f[1], f[2], f[3]});
        }
    }
    if (pid == GetCurrentProcessId()) return;  // the same game: Luz was reloaded, its session goes on
    if (crashed && running && !alive(pid)) *crashed = changes;
    writeLines(file, {"pid=" + std::to_string(GetCurrentProcessId()), "running=1"});
}

void recordChange(const std::wstring& file, const Change& c) {
    std::vector<std::string> ls = lines(file);
    std::vector<std::string> out;
    std::string before = c.before;
    for (const std::string& l : ls) {
        if (l.rfind("change=", 0) == 0) {
            auto f = fields(l.substr(7));
            if (f.size() == 4 && wide(f[0]) == c.mod && f[1] == c.setting) {
                before = f[2];  // the first change of it holds what it was
                continue;
            }
        }
        out.push_back(l);
    }
    if (before != c.after)
        out.push_back("change=" + esc(utf8(c.mod)) + "|" + esc(c.setting) + "|" + esc(before) + "|" + esc(c.after));
    writeLines(file, out);
}

void endSession(const std::wstring& file) {
    std::vector<std::string> out;
    for (const std::string& l : lines(file)) out.push_back(l == "running=1" ? "running=0" : l);
    writeLines(file, out);
}

}  // namespace luz
