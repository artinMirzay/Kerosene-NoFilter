// White-box test of the actual timecycle callback. Invoke it with a C++
// stand-in for the weather update. No GTA instructions or files are used.
#include "../src/timecycle.cpp"
#include "fixture.h"
#include <cstdio>
#include <initializer_list>

int calls = 0;
float weather = .25f;

uint64_t weatherUpdate(void* self) {
    ++calls;
    assert(self == &weather);
    for (unsigned i = 0; i < varCount; ++i) g_game.frame[i * 2] = weather;
    return 0x1234567890123456ULL;
}

int main() {
    Fixture fake;
    g_game.base = fake.base;
    assert(locate() == Waiting);
    assert(g_game.frame == fake.frame && g_game.names == fake.names && g_game.count == fake.count);
    *fake.count = 0;
    assert(resolveSlots() == Waiting);
    *fake.count = varCount;
    fake.table[2].index = maxNames;
    assert(resolveSlots() == InvalidData);
    fake.table[2].index = (varCount - 3) * 2;
    assert(resolveSlots() == Installing);
    g_original.store(weatherUpdate);
    g_state.store(Active);
    Settings s;
    Sample sample{};
    assert(nfApplyV1(fake.base, s.keep, &sample) == Pending);
    assert(afterWeather(&weather) == 0x1234567890123456ULL && calls == 1);
    assert(nfApplyV1(fake.base, s.keep, &sample) == Active);
    for (unsigned i = 0; i < varCount; ++i) {
        assert(fake.frame[2*i] == (variables[i].group <= Colour ? variables[i].neutral : weather));
        assert(fake.frame[2*i + 1] == 0);
        if (variables[i].group <= Colour) assert(sample.game[i] == weather);
    }
    for (float& keep : s.keep) keep = .5f;
    nfApplyV1(fake.base, s.keep, nullptr);
    for (float raw : {.75f, .75f, .5f, -.25f}) {
        weather = raw;
        afterWeather(&weather);
        for (unsigned i = 0; i < varCount; ++i)
            assert(fake.frame[2*i] == (raw + variables[i].neutral) / 2);
    }
    weather = NAN;
    afterWeather(&weather);
    assert(std::isnan(fake.frame[0]));
    weather = .625f;
    nfReleaseV1();
    afterWeather(&weather);
    assert(fake.frame[0] == weather);
    nfApplyV1(fake.base, s.keep, nullptr);
    g_until.store(1);
    afterWeather(&weather);
    assert(fake.frame[0] == weather);
    nfApplyV1(fake.base, s.keep, nullptr);
    *fake.names = nullptr;
    afterWeather(&weather);
    assert(fake.frame[0] == weather && g_state.load() == Changed);
    puts("PASS - synthetic weather, fresh values, unrelated slots, release, heartbeat and changed table");
}
