#include "core/manifest.h"

#include <windows.h>

#include <cstdio>

namespace luz {
namespace {

std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

double num(const Json& j, const char* key, double fallback) {
    const Json* v = j.get(key);
    return v && v->type == Json::Type::Number ? v->number : fallback;
}

// A JSON value as the text it stands for in an INI file: "1" for true and 1, the string itself for a string.
std::string text(const Json* v, const std::string& fallback) {
    if (!v) return fallback;
    switch (v->type) {
    case Json::Type::String: return v->string;
    case Json::Type::Bool: return v->boolean ? "1" : "0";
    case Json::Type::Number: {
        char b[32];
        snprintf(b, sizeof(b), "%g", v->number);
        return b;
    }
    default: return fallback;
    }
}

bool split(const std::string& sectionKey, std::wstring& section, std::wstring& key) {
    size_t dot = sectionKey.find('.');
    if (dot == std::string::npos || dot == 0 || dot + 1 >= sectionKey.size()) return false;
    section = wide(sectionKey.substr(0, dot));
    key = wide(sectionKey.substr(dot + 1));
    return true;
}

}  // namespace

bool readManifest(const std::wstring& path, Manifest& out, std::string* err) {
    out = Manifest{};
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        if (err) *err = "not there";
        return false;
    }
    LARGE_INTEGER size{};
    std::string body;
    bool read = GetFileSizeEx(f, &size) && size.QuadPart < (1 << 20);
    if (read) {
        body.resize(static_cast<size_t>(size.QuadPart));
        DWORD got = 0;
        read = ReadFile(f, body.data(), static_cast<DWORD>(body.size()), &got, nullptr) && got == body.size();
    }
    CloseHandle(f);
    if (!read) {
        if (err) *err = "can't read it (or over 1 MiB)";
        return false;
    }
    Json j;
    if (!parseJson(body, j, err)) return false;
    const Json* version = j.get("luz");
    if (!version || version->type != Json::Type::Number || version->number != 1) {
        if (err) *err = "no \"luz\": 1";
        return false;
    }
    out.info.name = j.str("name");
    out.logo = j.str("logo");
    out.info.author = j.str("author");
    out.info.version = j.str("version");
    out.info.description = j.str("description");
    const Json* lu = j.get("liveUnload");
    out.liveUnload = lu && lu->type == Json::Type::Bool && lu->boolean;
    out.settingsFile = j.str("settingsFile");
    out.applies = j.str("applies", "restart");
    out.settingsFormat = j.str("settingsFormat", "ini");
    out.keyFormat = j.str("keyFormat", "name");
    if (const Json* tr = j.get("i18n"); tr && tr->type == Json::Type::Object)
        for (const auto& [lang, table] : tr->object)
            if (table.type == Json::Type::Object)
                for (const auto& [en, text] : table.object)
                    if (text.type == Json::Type::String) out.i18n[lang][en] = text.string;
    if (const Json* hk = j.get("hotkeys"); hk && hk->type == Json::Type::Array)
        for (const Json& h : hk->array)
            if (h.type == Json::Type::Object) out.hotkeys.push_back({h.str("key"), h.str("what"), h.str("setting")});
    if (const Json* pages = j.get("pages"); pages && pages->type == Json::Type::Array) {
        for (const Json& p : pages->array) {
            if (p.type != Json::Type::Object) continue;
            Page page;
            page.title = p.str("title");
            if (const Json* items = p.get("items"); items && items->type == Json::Type::Array) {
                for (const Json& it : items->array) {
                    if (it.type != Json::Type::Object) continue;
                    Setting s;
                    std::string type = it.str("type");
                    s.label = it.str("label");
                    s.setting = it.str("setting");
                    s.help = it.str("help");
                    s.def = text(it.get("default"), "");
                    if (type == "toggle") {
                        s.type = SettingType::Toggle;
                        s.on = text(it.get("on"), "1");
                        s.off = text(it.get("off"), "0");
                    } else if (type == "choice") {
                        s.type = SettingType::Choice;
                        if (const Json* o = it.get("options"); o && o->type == Json::Type::Array)
                            for (const Json& opt : o->array)
                                if (opt.type == Json::Type::Object)
                                    s.options.push_back({text(opt.get("value"), ""), opt.str("label")});
                        if (s.options.empty()) continue;
                    } else if (type == "slider") {
                        s.type = SettingType::Slider;
                        s.min = num(it, "min", 0);
                        s.max = num(it, "max", 1);
                        s.step = num(it, "step", 1);
                        s.format = it.str("format");
                        if (const Json* l = it.get("labels"); l && l->type == Json::Type::Array)
                            for (const Json& x : l->array) s.labels.push_back(x.type == Json::Type::String ? x.string : "");
                        if (!(s.max > s.min) || !(s.step > 0)) continue;
                    } else if (type == "key") {
                        s.type = SettingType::Key;
                    } else if (type == "info") {
                        s.type = SettingType::Info;
                    } else {
                        continue;
                    }
                    if (s.type != SettingType::Info && s.setting.empty()) continue;
                    if (s.type != SettingType::Info && out.settingsFormat == "ini" &&
                        s.setting.find('.') == std::string::npos)
                        continue;
                    page.items.push_back(std::move(s));
                }
            }
            if (!page.items.empty()) out.pages.push_back(std::move(page));
        }
    }
    return true;
}

bool readManifestInfo(const std::wstring& path, ManifestInfo& out, std::string* err) {
    Manifest m;
    if (!readManifest(path, m, err)) return false;
    out = m.info;
    return true;
}

std::wstring settingsPath(const Manifest& m, const std::wstring& dir) {
    if (m.settingsFile.empty()) return {};
    std::wstring raw = wide(m.settingsFile);
    wchar_t buf[MAX_PATH * 2];
    DWORD n = ExpandEnvironmentStringsW(raw.c_str(), buf, MAX_PATH * 2);
    std::wstring p = n && n <= MAX_PATH * 2 ? std::wstring(buf) : raw;
    bool absolute = p.size() > 2 && (p[1] == L':' || (p[0] == L'\\' && p[1] == L'\\'));
    return absolute ? p : dir + L"\\" + p;
}

std::string settingGet(const Manifest& m, const std::wstring& file, const std::string& key, const std::string& fallback) {
    return m.settingsFormat == "keyvalue" ? kvGet(file, key, fallback) : iniGet(file, key, fallback);
}

bool settingSet(const Manifest& m, const std::wstring& file, const std::string& key, const std::string& value) {
    return m.settingsFormat == "keyvalue" ? kvSet(file, key, value) : iniSet(file, key, value);
}

std::string translate(const Manifest& m, const std::string& lang, const std::string& text) {
    auto t = m.i18n.find(lang);
    if (t == m.i18n.end()) return text;
    auto it = t->second.find(text);
    return it == t->second.end() || it->second.empty() ? text : it->second;
}

namespace {

bool readAll(const std::wstring& file, std::string& out) {
    HANDLE f = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(f, &size) && size.QuadPart < (4 << 20);
    if (ok) {
        out.resize(static_cast<size_t>(size.QuadPart));
        DWORD got = 0;
        ok = ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &got, nullptr) && got == out.size();
    }
    CloseHandle(f);
    return ok;
}

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

}  // namespace

std::string kvGet(const std::wstring& file, const std::string& key, const std::string& fallback) {
    std::string body;
    if (!readAll(file, body)) return fallback;
    size_t at = 0;
    while (at <= body.size()) {
        size_t end = body.find('\n', at);
        std::string line = body.substr(at, end == std::string::npos ? std::string::npos : end - at);
        size_t eq = line.find('=');
        if (eq != std::string::npos && trim(line.substr(0, eq)) == key) return trim(line.substr(eq + 1));
        if (end == std::string::npos) break;
        at = end + 1;
    }
    return fallback;
}

bool kvSet(const std::wstring& file, const std::string& key, const std::string& value) {
    std::string body;
    readAll(file, body);  // a file that isn't there yet starts empty
    const bool crlf = body.find("\r\n") != std::string::npos;
    std::string out;
    bool done = false;
    size_t at = 0;
    while (at < body.size()) {
        size_t end = body.find('\n', at);
        std::string line = body.substr(at, end == std::string::npos ? std::string::npos : end - at);
        size_t eq = line.find('=');
        if (!done && eq != std::string::npos && trim(line.substr(0, eq)) == key) {
            line = key + "=" + value + (crlf ? "\r" : "");
            done = true;
        }
        out += line;
        if (end == std::string::npos) break;
        out += '\n';
        at = end + 1;
    }
    if (!done) {
        if (!out.empty() && out.back() != '\n') out += crlf ? "\r\n" : "\n";
        out += key + "=" + value + (crlf ? "\r\n" : "\n");
    }
    // Write beside it and swap, so a reader never sees half a file.
    std::wstring tmp = file + L".luz-tmp";
    HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    bool ok = WriteFile(f, out.data(), static_cast<DWORD>(out.size()), &wrote, nullptr) && wrote == out.size();
    CloseHandle(f);
    if (!ok || !MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

std::string iniGet(const std::wstring& ini, const std::string& sectionKey, const std::string& fallback) {
    std::wstring section, key;
    if (!split(sectionKey, section, key)) return fallback;
    wchar_t buf[1024];
    const wchar_t* none = L"\x01";
    GetPrivateProfileStringW(section.c_str(), key.c_str(), none, buf, 1024, ini.c_str());
    if (wcscmp(buf, none) == 0) return fallback;
    return narrow(buf);
}

bool iniSet(const std::wstring& ini, const std::string& sectionKey, const std::string& value) {
    std::wstring section, key;
    if (!split(sectionKey, section, key)) return false;
    return WritePrivateProfileStringW(section.c_str(), key.c_str(), wide(value).c_str(), ini.c_str()) != FALSE;
}

}  // namespace luz
