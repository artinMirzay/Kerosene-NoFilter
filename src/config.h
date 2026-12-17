// Optional plain-text equivalent of No Filter's Luau SETTINGS block.
#pragma once
#include "filters.h"
#include "keys.h"
#include <algorithm>
#include <charconv>
#include <cstring>

namespace nf {
inline int parseKey(const char* key) {
    if (!key || !*key || std::strcmp(key, "NONE") == 0 || std::strcmp(key, "none") == 0) return 0;
    return resolve_virtual_key(key);
}

inline std::string_view trim(std::string_view s) {
    size_t i = s.find_first_not_of(" \t\r");
    if (i == s.npos) return {};
    return s.substr(i, s.find_last_not_of(" \t\r") + 1 - i);
}

inline bool parseSettings(std::string_view text, Settings& out) {
    Settings next = out;
    if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    if (text.find('\0') != text.npos) return false;
    bool any = false;
    while (!text.empty()) {
        size_t end = text.find('\n');
        auto line = trim(text.substr(0, end));
        text.remove_prefix(end == text.npos ? text.size() : end + 1);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        size_t eq = line.find('=');
        if (eq == line.npos) return false;
        auto name = trim(line.substr(0, eq));
        auto value = trim(line.substr(eq + 1));
        any = true;
        if (name == "compare_key") {
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
                value = value.substr(1, value.size() - 2);
            if (value.size() >= sizeof next.key) return false;
            value.copy(next.key, value.size());
            next.key[value.size()] = 0;
            if (parseKey(next.key) < 0) return false;
            continue;
        }
        int i = 0;
        while (i < Groups && name != filters[i].setting) ++i;
        if (i == Groups || value.empty()) return false;
        if (value == "true") next.keep[i] = 0;
        else if (value == "false") next.keep[i] = 1;
        else {
            float n = 0;
            auto last = value.data() + value.size();
            auto result = std::from_chars(value.data(), last, n);
            if (result.ec != std::errc{} || result.ptr != last || !std::isfinite(n)) return false;
            next.keep[i] = std::clamp(n, 0.f, 1.f);
        }
    }
    if (any) out = next;
    return any;
}
} // namespace nf
