#include "config.h"
#include "profile.h"
#include <cassert>
#include <cstdio>
using namespace nf;

int main() {
    static_assert(hashName("PLAYER") == 0x6f0783f5);
    static_assert(hashName("hh_ly1_minIntensity") == hashName("HH_LY1_MININTENSITY"));
    Settings s;
    assert(!s.original() && s.keep[0] == 0 && s.keep[1] == 0 && s.keep[2] == 1 && s.keep[3] == 1 && s.keep[4] == 1);
    assert(parseKey(s.key) == 'U' && parseKey("") == 0 && parseKey("NONE") == 0);
    assert(parseKey("u") == 'U' && parseKey("NumPad1") == 0x61 && parseKey("F24") == 0x87);
    assert(parseKey("F25") < 0 && parseKey("TOO-LONG-FOR-A-KEY") < 0);
    for (auto k : kNamedKeys) assert(resolve_virtual_key(k.name) == k.vk);
    for (auto k : kExtraPunctuation) assert(resolve_virtual_key(k.name) == k.vk);
    assert(parseSettings("\xEF\xBB\xBF# preset\r\n vignette = false\r\ncolour_filter = 1\n compare_key = \"\"\n", s));
    assert(s.original() && !*s.key);
    assert(parseSettings("compare_key=F8\nfilm_grain = true\nlens_effects = 0.125\nheat_haze = 2\nvignette=-1", s));
    assert(s.keep[2] == 0 && s.keep[3] == .125f && s.keep[4] == 1 && s.keep[0] == 0 && parseKey(s.key) == 0x77);
    for (const char* bad : {"", "# only", "typo=1", "heat_haze=nan", "film_grain=inf", "vignette=0.1junk",
                            "lens_effects=1\ncompare_key=bogus", "film_grain=", "heat_haze"}) {
        assert(!parseSettings(bad, s));
        assert(s.keep[3] == .125f && parseKey(s.key) == 0x77);
    }

    Name table[varCount + 1]{};
    unsigned numbers[Groups]{}, ones = 0;
    for (unsigned i = 0; i < varCount; ++i) {
        const auto& v = variables[i];
        ++numbers[v.group];
        ones += v.neutral == 1;
        assert(blend(.25f, v.neutral, 1) == .25f && blend(.25f, v.neutral, 0) == v.neutral);
        assert(blend(.25f, v.neutral, .5f) == (v.neutral == 1 ? .625f : .125f));
        table[varCount - 1 - i] = {hashName(v.name), 2 * i};
    }
    assert(ones == 3 && numbers[0] == 11 && numbers[1] == 2 && numbers[2] == 1 && numbers[3] == 4 && numbers[4] == 8);
    Slots slots;
    assert(slots.resolve(table, varCount));
    for (unsigned i = 0; i < varCount; ++i) assert(slots.index[i] == 2 * i);
    assert(!slots.resolve(nullptr, varCount) && !slots.resolve(table, varCount - 1) && !slots.resolve(table, maxNames + 1));
    table[varCount] = table[0];
    assert(!slots.resolve(table, varCount + 1));
    table[0].index = table[1].index;
    assert(!slots.resolve(table, varCount));
    table[0].index = maxNames;
    assert(!slots.resolve(table, varCount));

    const int16_t pattern[] = {7, -1, 13};
    const uint8_t bytes[] = {7, 1, 1, 7, 9, 13, 1, 7, 0, 13};
    uint32_t rva = 0;
    assert(findUnique(bytes, 2, 1, pattern, rva) && !rva);
    assert(findUnique(bytes, 6, 8, pattern, rva) && rva == 11);
    assert(!findUnique(bytes + 6, 4, 14, pattern, rva));
    assert(relative(100, -20, 4, 4) == 88);
    assert(!relative(10, -50, 0, 4) && !relative(imageSize - 5, 0, 0, 8));
    puts("PASS - all filters, blend strengths, names, keys, settings and profile bounds");
}
