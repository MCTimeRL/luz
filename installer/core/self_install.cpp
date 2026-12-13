#include "self_install.h"

#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <filesystem>

#include "core/catalog.h"

namespace luz::inst {
namespace {

namespace fs = std::filesystem;

std::wstring envW(const wchar_t* name) {
    wchar_t buf[1024]{};
    DWORD n = GetEnvironmentVariableW(name, buf, static_cast<DWORD>(std::size(buf)));
    return (n > 0 && n < std::size(buf)) ? std::wstring(buf, n) : std::wstring();
}

bool setRegStr(HKEY root, const wchar_t* subKey, const wchar_t* name, const std::wstring& value) {
    HKEY key = nullptr;
    if (RegCreateKeyExW(root, subKey, 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS) return false;
    const DWORD bytes = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
    const LONG rc = RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()), bytes);
    RegCloseKey(key);
    return rc == ERROR_SUCCESS;
}

bool setRegDword(HKEY root, const wchar_t* subKey, const wchar_t* name, DWORD value) {
    HKEY key = nullptr;
    if (RegCreateKeyExW(root, subKey, 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS) return false;
    const LONG rc = RegSetValueExW(key, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value));
    RegCloseKey(key);
    return rc == ERROR_SUCCESS;
}

bool createShortcut(const std::wstring& lnkPath, const std::wstring& targetExe, const std::wstring& workDir,
                    const std::wstring& desc) {
    IShellLinkW* sl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW,
                                reinterpret_cast<void**>(&sl))))
        return false;
    sl->SetPath(targetExe.c_str());
    sl->SetWorkingDirectory(workDir.c_str());
    sl->SetDescription(desc.c_str());
    sl->SetIconLocation(targetExe.c_str(), 0);
    IPersistFile* pf = nullptr;
    bool ok = false;
    if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&pf)))) {
        std::error_code ec;
        fs::create_directories(fs::path(lnkPath).parent_path(), ec);
        ok = SUCCEEDED(pf->Save(lnkPath.c_str(), TRUE));
        pf->Release();
    }
    sl->Release();
    return ok;
}

std::wstring knownFolderPath(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    if (FAILED(SHGetKnownFolderPath(id, 0, nullptr, &p)) || !p) return {};
    std::wstring res(p);
    CoTaskMemFree(p);
    return res;
}

}  // namespace

std::wstring selfInstallDir() {
    const std::wstring local = envW(L"LOCALAPPDATA");
    return local.empty() ? L"." : (local + L"\\Luz");
}

std::wstring selfInstalledExePath() { return selfInstallDir() + L"\\LuzInstaller.exe"; }

std::wstring pendingStageDir() { return selfInstallDir() + L"\\pending"; }

std::wstring currentExePath() {
    wchar_t buf[MAX_PATH * 2]{};
    DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    return n > 0 ? std::wstring(buf, n) : std::wstring();
}

bool isRunningFromInstalledLocation() {
    return _wcsicmp(currentExePath().c_str(), selfInstalledExePath().c_str()) == 0;
}

bool ensureSelfInstalled(bool createDesktopShortcut, std::string* err) {
    const std::wstring dir = selfInstallDir();
    const std::wstring dst = selfInstalledExePath();
    const std::wstring cur = currentExePath();
    std::error_code ec;
    fs::create_directories(dir, ec);

    if (!cur.empty() && _wcsicmp(cur.c_str(), dst.c_str()) != 0) {
        if (!CopyFileW(cur.c_str(), dst.c_str(), FALSE)) {
            // If another instance holds dst, keep going if dst already exists.
            if (GetFileAttributesW(dst.c_str()) == INVALID_FILE_ATTRIBUTES) {
                if (err) *err = "could not copy LuzInstaller.exe to %LOCALAPPDATA%\\Luz";
                return false;
            }
        }
    }

    const std::wstring verW = utf8ToWide(kInstallerVersion);
    setRegStr(HKEY_CURRENT_USER, L"Software\\Luz", L"InstallerPath", dst);
    setRegStr(HKEY_CURRENT_USER, L"Software\\Luz", L"InstallDir", dir);
    setRegStr(HKEY_CURRENT_USER, L"Software\\Luz", L"Version", verW);

    // Windows "Apps & Features" entry (no UAC needed, HKCU).
    const wchar_t* uninstKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\LuzInstaller";
    setRegStr(HKEY_CURRENT_USER, uninstKey, L"DisplayName", L"Luz Installer");
    setRegStr(HKEY_CURRENT_USER, uninstKey, L"DisplayVersion", verW);
    setRegStr(HKEY_CURRENT_USER, uninstKey, L"Publisher", L"acuteflower");
    setRegStr(HKEY_CURRENT_USER, uninstKey, L"InstallLocation", dir);
    setRegStr(HKEY_CURRENT_USER, uninstKey, L"DisplayIcon", dst);
    setRegStr(HKEY_CURRENT_USER, uninstKey, L"URLInfoAbout", L"https://acuteflower.github.io/luz/");
    setRegStr(HKEY_CURRENT_USER, uninstKey, L"UninstallString", L"\"" + dst + L"\" --uninstall-self");
    setRegDword(HKEY_CURRENT_USER, uninstKey, L"NoModify", 1);
    setRegDword(HKEY_CURRENT_USER, uninstKey, L"NoRepair", 1);

    // luz:// URI handler.
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\luz", nullptr, L"URL:Luz Protocol");
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\luz", L"URL Protocol", L"");
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\luz\\DefaultIcon", nullptr, dst + L",0");
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\luz\\shell\\open\\command", nullptr,
              L"\"" + dst + L"\" --uri \"%1\"");

    // Start Menu shortcut (+ optional Desktop shortcut).
    if (const std::wstring programs = knownFolderPath(FOLDERID_Programs); !programs.empty()) {
        createShortcut(programs + L"\\Luz.lnk", dst, dir, L"Luz Installer & Updater for GTA VI (VODKA)");
    }
    if (createDesktopShortcut) {
        if (const std::wstring desktop = knownFolderPath(FOLDERID_Desktop); !desktop.empty()) {
            createShortcut(desktop + L"\\Luz.lnk", dst, dir, L"Luz Installer & Updater for GTA VI (VODKA)");
        }
    }
    return true;
}

void saveRegistrySetupPaths(const std::wstring& modsDir, const std::wstring& gameDir, const std::wstring& vodkaExe) {
    if (!modsDir.empty()) setRegStr(HKEY_CURRENT_USER, L"Software\\Luz", L"ModsDir", modsDir);
    if (!gameDir.empty()) setRegStr(HKEY_CURRENT_USER, L"Software\\Luz", L"GameDir", gameDir);
    if (!vodkaExe.empty()) setRegStr(HKEY_CURRENT_USER, L"Software\\Luz", L"VodkaExe", vodkaExe);
}

bool startSelfUpdate(const std::wstring& downloadUrl, const std::string& expectedSha256, const ProgressFn& onProgress,
                     const std::atomic<bool>* cancel, std::string* err) {
    const std::wstring newExe = selfInstallDir() + L"\\LuzInstaller.new.exe";
    std::string derr;
    if (!downloadFile(downloadUrl, newExe, onProgress, cancel, &derr)) {
        if (err) *err = "Self-update download failed: " + derr;
        return false;
    }
    std::string actualSha;
    if (!sha256File(newExe, actualSha, &derr)) {
        DeleteFileW(newExe.c_str());
        if (err) *err = "Self-update SHA-256 failed: " + derr;
        return false;
    }
    if (!expectedSha256.empty() && actualSha != expectedSha256) {
        DeleteFileW(newExe.c_str());
        if (err) *err = "Self-update SHA-256 mismatch";
        return false;
    }
    const std::wstring target = selfInstalledExePath();
    std::wstring cmd = L"\"" + newExe + L"\" --finish-self-update --target \"" + target + L"\" --pid " +
                       std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(newExe.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, selfInstallDir().c_str(), &si,
                        &pi)) {
        if (err) *err = "Could not launch updated installer";
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

bool finishSelfUpdate(const std::wstring& targetPath, uint32_t oldPid) {
    if (oldPid) {
        HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, oldPid);
        if (h) {
            WaitForSingleObject(h, 10000);
            CloseHandle(h);
        }
    }
    const std::wstring self = currentExePath();
    bool copied = false;
    for (int i = 0; i < 20; ++i) {
        if (CopyFileW(self.c_str(), targetPath.c_str(), FALSE)) {
            copied = true;
            break;
        }
        Sleep(150);
    }
    if (!copied) return false;
    std::wstring cmd = L"\"" + targetPath + L"\" --cleanup-file \"" + self + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(targetPath.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, selfInstallDir().c_str(),
                       &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    return true;
}

bool spawnPendingWaiter(uint32_t pid, const std::wstring& stageDir) {
    const std::wstring exe = isRunningFromInstalledLocation() ? currentExePath() : selfInstalledExePath();
    std::wstring cmd = L"\"" + exe + L"\" --wait-apply --pid " + std::to_wstring(pid) + L" --pending \"" + stageDir +
                       L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, DETACHED_PROCESS | CREATE_NO_WINDOW, nullptr,
                        selfInstallDir().c_str(), &si, &pi)) {
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

bool uninstallSelf() {
    if (const std::wstring programs = knownFolderPath(FOLDERID_Programs); !programs.empty())
        DeleteFileW((programs + L"\\Luz.lnk").c_str());
    if (const std::wstring desktop = knownFolderPath(FOLDERID_Desktop); !desktop.empty())
        DeleteFileW((desktop + L"\\Luz.lnk").c_str());

    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\LuzInstaller");
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Classes\\luz");
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Luz");

    const std::wstring dir = selfInstallDir();
    const std::wstring self = currentExePath();
    if (_wcsicmp(self.c_str(), selfInstalledExePath().c_str()) == 0) {
        std::wstring cmd = L"cmd.exe /c ping 127.0.0.1 -n 3 >nul & rmdir /s /q \"" + dir + L"\"";
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
    } else {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
    return true;
}

}  // namespace luz::inst
