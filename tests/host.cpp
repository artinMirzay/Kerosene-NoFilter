// Loads the shipping ASI/DLL with a minimal Kerosene ABI 1.1 host.
#include "kerosene_addon.h"
#include "fixture.h"
#include <cstdio>
#include <string>
extern "C" {
__declspec(dllimport) void setImage(void*);
__declspec(dllimport) bool registered();
__declspec(dllimport) void press(unsigned, bool, bool);
}

namespace {
struct Row {
    KeroToggleFn toggle{};
    KeroFloatFn slider{};
    KeroStringFn input{};
    KeroActionFn action{};
    KeroTextFn text{};
    void* user{};
    bool on{}, saved{};
    float value{};
    std::string key;
};
Row rows[16];
unsigned last = 0, state = 0;
KeroTickFn tick;
KeroEventFn off;
unsigned errors = 0, reports = 0;
std::string status() {
    char text[96];
    rows[2].text(nullptr, text, sizeof text);
    return text;
}
void step(double seconds = .2) { tick(nullptr, seconds); }
void toggle(int row, bool v) { rows[row].on = v; rows[row].toggle(nullptr, v); }

KeroseneApiV1 host() {
    KeroseneApiV1 a{};
    a.size = offsetof(KeroseneApiV1, spawn_vehicle);
    a.abi_major = a.abi_minor = 1;
    a.game_build = build;
    a.menu_create = [](void*, const char* name) -> KeroMenu { assert(!strcmp(name,"No Filter")); return 1; };
    a.add_toggle = [](void*, KeroMenu, const char*, const char*, int32_t on, KeroToggleFn fn, void*) {
        auto& row = rows[++last]; row.toggle = fn; row.on = on; return last;
    };
    a.add_info = [](void*, KeroMenu, const char*, const char*, KeroTextFn fn, void*) {
        rows[++last].text = fn; return last;
    };
    a.add_header = [](void*, KeroMenu, const char*) { return ++last; };
    a.add_float = [](void*, KeroMenu, const char*, const char*, float v, float low, float high, float,
                     const char*, KeroFloatFn fn, void* user) {
        assert(low == 0 && high == 100);
        auto& r = rows[++last]; r.value = v; r.slider = fn; r.user = user; return last;
    };
    a.add_text_input = [](void*, KeroMenu, const char*, const char*, const char*, const char* key,
                          KeroStringFn fn, void*) {
        auto& r = rows[++last]; r.key = key; r.input = fn; return last;
    };
    a.add_action = [](void*, KeroMenu, const char*, const char*, KeroActionFn fn, void*) {
        rows[++last].action = fn; return last;
    };
    a.item_set_saved = [](void*, KeroItem i, int32_t v) { rows[i].saved = v; return 0; };
    a.item_set_toggle = [](void*, KeroItem i, int32_t v) { rows[i].on = v; return 0; };
    a.item_set_float = [](void*, KeroItem i, float v) { rows[i].value = v; return 0; };
    a.item_set_text = [](void*, KeroItem i, const char* v) { rows[i].key = v; return 0; };
    a.register_tick = [](void*, KeroTickFn fn, void*) { tick = fn; return 0; };
    a.subscribe = [](void*, uint32_t type, KeroEventFn fn, void*) {
        assert(type == KEROSENE_EVENT_EFFECTS_OFF); off = fn; return 1;
    };
    a.get_state = [](void*) { return state; };
    a.get_data_dir = [](void*, char* out, uint32_t cap) { snprintf(out,cap,".\\"); return 0; };
    a.notify = [](void*,const char*) {};
    a.log = [](void*,int32_t level,const char*) { if (level) ++errors; else ++reports; };
    return a;
}
void writeConfig(const char* config) {
    auto f = fopen("nofilter.ini","wb"); assert(f);
    fputs(config,f); fclose(f);
}
}

int main(int argc, char** argv) {
    assert(argc == 2);
    std::string mode = argv[1];
    Fixture fake(mode == "duplicate", mode == "wrong");
    setImage(fake.base);
    auto mod = LoadLibraryW(L"NoFilter.asi");
    if (!mod) { printf("Load error %lu\n", GetLastError()); return 1; }
    auto info = reinterpret_cast<KeroseneAddonInfoFn>(GetProcAddress(mod,"kerosene_addon_info"));
    auto init = reinterpret_cast<KeroseneAddonInitFn>(GetProcAddress(mod,"kerosene_addon_init"));
    auto shutdown = reinterpret_cast<KeroseneAddonShutdownFn>(GetProcAddress(mod,"kerosene_addon_shutdown"));
    assert(info && init && shutdown);
    KeroseneAddonInfoV1 meta{};
    meta.size = sizeof meta;
    assert(info(&meta) == 0 && meta.abi_minor == 1 && !strcmp(meta.name,"No Filter"));
    auto api = host();
    auto old = api;
    old.size = offsetof(KeroseneApiV1, item_set_saved);
    assert(init(&old) == KEROSENE_UNSUPPORTED_ABI);
    assert(init(&api) == 0 && registered() && last == 11);
    assert(rows[1].saved && !rows[1].on && !rows[3].saved);
    for (int i = 5; i <= 9; ++i) assert(rows[i].saved && rows[i].value == (i <= 6 ? 0 : 100));
    assert(rows[10].key == "U" && rows[10].saved);
    step();
    assert(status() == "Off" && fake.base[0x1100] == updatePattern[0]);
    if (mode == "menu") {
        api.game_build = 0;
        toggle(1,true);
        step();
        assert(status() == "Needs 1.0.2.1" && errors == 1);
        state = KEROSENE_STATE_MENU_OPEN;
        press('U',false,false); step();
        state = 0; press('U',false,false); step();
        assert(!rows[3].on);
        press('U',false,false); step();
        assert(status() == "Game filters" && rows[3].on);
        press('U',true,false); press('U',false,true); step();
        assert(rows[3].on);
        press('U',false,false); step();
        assert(!rows[3].on);
        rows[10].input(nullptr,"F8");
        rows[10].input(nullptr,"invalid key");
        assert(rows[10].key == "F8");
        press('U',false,false); step(); assert(!rows[3].on);
        press(VK_F8,false,false); step(); assert(rows[3].on);
        rows[10].input(nullptr,"NONE");
        toggle(3,false);
        press(VK_F8,false,false); step(); assert(!rows[3].on);
        for (int i=5; i<=9; ++i) rows[i].slider(rows[i].user,100);
        step();
        assert(status() == "All at 100%");
        writeConfig("vignette = 0.125\ncompare_key = \"G\"\n");
        step(1.1); assert(rows[5].value == 12.5f && rows[10].key == "G");
        assert(DeleteFileA("nofilter.ini")); step(1.1);
        writeConfig("vignette = 0.8\nunknown = 2\n"); step(1.1);
        assert(rows[5].value == 12.5f && DeleteFileA("nofilter.ini"));
        rows[11].action(nullptr);
        assert(rows[10].key == "U" && rows[5].value == 0);
        off(nullptr,nullptr);
        assert(!rows[1].on && !rows[3].on && status() == "Off");
        shutdown(); assert(!registered());
        last = 0;
        assert(init(&api) == 0 && registered() && status() == "Off");
    } else {
        if (mode == "missing") fake.table[0].hash = 0;
        toggle(1,true);
        std::string expected = mode == "duplicate" ? "Profile mismatch" : mode == "wrong" ? "Needs 1.0.2.1" :
                               mode == "missing" ? "Invalid timecycle data" : "Waiting for update";
        for (int i = 0; i < 1000 && status() != expected; ++i) { step(); Sleep(5); }
        if (status() != expected) { printf("Expected %s, got %s\n", expected.c_str(), status().c_str()); return 1; }
        assert((mode == "valid") == (fake.base[0x1100] != updatePattern[0]));
        toggle(1,false);
        assert(status() == "Off");
    }
    shutdown(); assert(!registered());
    assert(FreeLibrary(mod));
    printf("PASS - Windows loader, addon lifecycle and %s fixture\n", mode.c_str());
}
