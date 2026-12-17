// Keyboard names and resolver adapted from letilav0/VISE plugins/luau/src/input_keys.cpp (MIT).
#pragma once
#include <array>
#include <string_view>

namespace nf {
struct KeyNameEntry {
    std::string_view name;
    int vk;
};

constexpr std::array<KeyNameEntry, 82> kNamedKeys{{
    // Mouse
    {"LMB", 0x01},
    {"MOUSE1", 0x01},
    {"RMB", 0x02},
    {"MOUSE2", 0x02},
    {"MMB", 0x04},
    {"MOUSE3", 0x04},
    {"XBUTTON1", 0x05},
    {"MOUSE4", 0x05},
    {"XBUTTON2", 0x06},
    {"MOUSE5", 0x06},
    // Editing & Navigation
    {"BACKSPACE", 0x08},
    {"BACK", 0x08},
    {"TAB", 0x09},
    {"ENTER", 0x0D},
    {"RETURN", 0x0D},
    {"SHIFT", 0x10},
    {"CTRL", 0x11},
    {"CONTROL", 0x11},
    {"ALT", 0x12},
    {"MENU", 0x12},
    {"PAUSE", 0x13},
    {"CAPSLOCK", 0x14},
    {"CAPS", 0x14},
    {"ESC", 0x1B},
    {"ESCAPE", 0x1B},
    {"SPACE", 0x20},
    {"SPACEBAR", 0x20},
    {"PAGEUP", 0x21},
    {"PGUP", 0x21},
    {"PAGEDOWN", 0x22},
    {"PGDN", 0x22},
    {"END", 0x23},
    {"HOME", 0x24},
    {"LEFT", 0x25},
    {"UP", 0x26},
    {"RIGHT", 0x27},
    {"DOWN", 0x28},
    {"INSERT", 0x2D},
    {"INS", 0x2D},
    {"DELETE", 0x2E},
    {"DEL", 0x2E},
    // Numpad
    {"NUMPAD0", 0x60},
    {"NUMPAD1", 0x61},
    {"NUMPAD2", 0x62},
    {"NUMPAD3", 0x63},
    {"NUMPAD4", 0x64},
    {"NUMPAD5", 0x65},
    {"NUMPAD6", 0x66},
    {"NUMPAD7", 0x67},
    {"NUMPAD8", 0x68},
    {"NUMPAD9", 0x69},
    {"NUM0", 0x60},
    {"NUM1", 0x61},
    {"NUM2", 0x62},
    {"NUM3", 0x63},
    {"NUM4", 0x64},
    {"NUM5", 0x65},
    {"NUM6", 0x66},
    {"NUM7", 0x67},
    {"NUM8", 0x68},
    {"NUM9", 0x69},
    {"MULTIPLY", 0x6A},
    {"ADD", 0x6B},
    {"SUBTRACT", 0x6D},
    {"DECIMAL", 0x6E},
    {"DIVIDE", 0x6F},
    // Left/Right Modifiers
    {"LSHIFT", 0xA0},
    {"RSHIFT", 0xA1},
    {"LCTRL", 0xA2},
    {"LCONTROL", 0xA2},
    {"RCTRL", 0xA3},
    {"RCONTROL", 0xA3},
    {"LALT", 0xA4},
    {"LMENU", 0xA4},
    {"RALT", 0xA5},
    {"RMENU", 0xA5},
    // Punctuation
    {"SEMICOLON", 0xBA},
    {"EQUALS", 0xBB},
    {"PLUS", 0xBB},
    {"COMMA", 0xBC},
    {"MINUS", 0xBD},
    {"PERIOD", 0xBE},
}};

constexpr std::array<KeyNameEntry, 7> kExtraPunctuation{{
    {"SLASH", 0xBF},
    {"GRAVE", 0xC0},
    {"TILDE", 0xC0},
    {"LBRACKET", 0xDB},
    {"BACKSLASH", 0xDC},
    {"RBRACKET", 0xDD},
    {"APOSTROPHE", 0xDE},
}};

char to_upper_ascii(char ch) noexcept
{
    if (ch >= 'a' && ch <= 'z')
        return static_cast<char>(ch - 'a' + 'A');
    return ch;
}

inline int resolve_virtual_key(std::string_view name) noexcept
{
    if (name.empty() || name.size() > 16u)
        return -1;

    char upper_buf[16]{};
    for (std::size_t i = 0; i < name.size(); ++i)
        upper_buf[i] = to_upper_ascii(name[i]);
    const std::string_view upper(upper_buf, name.size());

    // Single character: A-Z, 0-9, or common symbol literals.
    if (upper.size() == 1u) {
        const char ch = upper[0];
        if (ch >= 'A' && ch <= 'Z')
            return static_cast<int>(ch);
        if (ch >= '0' && ch <= '9')
            return static_cast<int>(ch);
        switch (ch) {
        case '-': return 0xBD;
        case '=': return 0xBB;
        case '[': return 0xDB;
        case ']': return 0xDD;
        case ';': return 0xBA;
        case '\'': return 0xDE;
        case ',': return 0xBC;
        case '.': return 0xBE;
        case '/': return 0xBF;
        case '\\': return 0xDC;
        case '`': return 0xC0;
        default: return -1;
        }
    }

    // Function keys F1..F24.
    if (upper[0] == 'F' && (upper.size() == 2u || upper.size() == 3u)) {
        int num = 0;
        bool valid = true;
        for (std::size_t i = 1u; i < upper.size(); ++i) {
            if (upper[i] < '0' || upper[i] > '9') {
                valid = false;
                break;
            }
            num = num * 10 + (upper[i] - '0');
        }
        if (valid && num >= 1 && num <= 24)
            return 0x6F + num; // VK_F1 = 0x70
    }

    for (const auto& entry : kNamedKeys) {
        if (entry.name == upper)
            return entry.vk;
    }
    for (const auto& entry : kExtraPunctuation) {
        if (entry.name == upper)
            return entry.vk;
    }
    return -1;
}

} // namespace nf
