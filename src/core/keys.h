// Key names as ViceHook's plugins write them in their INI files ("F4", "NUMPAD8", "MULTIPLY"; ViceMenu's
// menu/settings.h), and as Luz shows them ("Num 8").
#pragma once
#include <windows.h>

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace luz {

struct KeyName {
    const char* name;
    int vk;
};

inline const KeyName kKeyNames[] = {
    {"RETURN", VK_RETURN}, {"ENTER", VK_RETURN},  {"ESCAPE", VK_ESCAPE},     {"SPACE", VK_SPACE},
    {"TAB", VK_TAB},       {"BACK", VK_BACK},     {"INSERT", VK_INSERT},     {"DELETE", VK_DELETE},
    {"HOME", VK_HOME},     {"END", VK_END},       {"PRIOR", VK_PRIOR},       {"PAGEUP", VK_PRIOR},
    {"NEXT", VK_NEXT},     {"PAGEDOWN", VK_NEXT}, {"UP", VK_UP},             {"DOWN", VK_DOWN},
    {"LEFT", VK_LEFT},     {"RIGHT", VK_RIGHT},   {"MULTIPLY", VK_MULTIPLY}, {"ADD", VK_ADD},
    {"SUBTRACT", VK_SUBTRACT}, {"DIVIDE", VK_DIVIDE}, {"DECIMAL", VK_DECIMAL},
};

inline int vkFromName(const std::string& raw) {
    std::string s;
    for (char c : raw) s += static_cast<char>(toupper(static_cast<unsigned char>(c)));
    if (s.size() == 1 && isalnum(static_cast<unsigned char>(s[0]))) return s[0];
    if (s.size() > 1 && s[0] == 'F') {
        int n = atoi(s.c_str() + 1);
        if (n >= 1 && n <= 24 && s.find_first_not_of("0123456789", 1) == std::string::npos) return VK_F1 + n - 1;
    }
    if (s.size() == 7 && s.compare(0, 6, "NUMPAD") == 0 && isdigit(static_cast<unsigned char>(s[6])))
        return VK_NUMPAD0 + (s[6] - '0');
    for (const auto& k : kKeyNames)
        if (s == k.name) return k.vk;
    if (s.size() > 2 && s[0] == '0' && s[1] == 'X') {
        long n = strtol(s.c_str() + 2, nullptr, 16);
        if (n > 0 && n < 255) return static_cast<int>(n);
    }
    return 0;
}

// The name to write: what vkFromName reads back.
inline std::string vkName(int vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, static_cast<char>(vk));
    if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "NUMPAD" + std::to_string(vk - VK_NUMPAD0);
    for (const auto& k : kKeyNames)
        if (k.vk == vk) return k.name;
    char b[8];
    snprintf(b, sizeof(b), "0x%02X", vk);
    return b;
}

// For the screen: "NUM 8" rather than NUMPAD8, "NUM *" rather than MULTIPLY.
inline std::string vkLabel(int vk) {
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "NUM " + std::to_string(vk - VK_NUMPAD0);
    switch (vk) {
    case VK_MULTIPLY: return "NUM *";
    case VK_ADD: return "NUM +";
    case VK_SUBTRACT: return "NUM -";
    case VK_DIVIDE: return "NUM /";
    case VK_DECIMAL: return "NUM .";
    case VK_RETURN: return "ENTER";
    case VK_ESCAPE: return "ESC";
    case VK_BACK: return "BACKSPACE";
    case VK_PRIOR: return "PAGE UP";
    case VK_NEXT: return "PAGE DOWN";
    default: return vkName(vk);
    }
}

}  // namespace luz
