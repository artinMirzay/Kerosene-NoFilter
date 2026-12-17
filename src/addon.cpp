// No Filter for Kerosene. C++ port of keiranross/nofilter, 2026-12-17. GPL-3.0.
#include "kerosene_addon.h"
#include "config.h"
#include "timecycle.h"
#include "profile.h"
#include "vicehook.h"
#include <cstdio>

namespace {
using namespace nf;
const KeroseneApiV1* g_api = nullptr;
struct Menu {
    KeroItem master{}, compare{}, sliders[Groups]{}, key{};
    Settings settings{};
    bool on{}, comparing{}, pressed{}, menuOpen{}, dirty{};
    int vk = 'U';
    State status = Off;
    double reportIn = 2, checkIn = 0, pollIn = 0, logIn = 0;
    wchar_t file[1024]{};
    FILETIME stamp{};
};
Menu g;
int groupIds[Groups] = {Vignette, Colour, Grain, Lens, Heat};

const char* statusText(State state) {
    switch (state) {
        case Off: return "Off";
        case Original: return "All at 100%";
        case Comparing: return "Game filters";
        case Locating: return "Checking game";
        case Waiting: return "Waiting for names";
        case Installing: return "Installing";
        case Pending: return "Waiting for update";
        case Active: return "Active";
        case Unsupported: return "Needs 1.0.2.1";
        case NoMatch: return "Profile mismatch";
        case InvalidData: return "Invalid timecycle data";
        case HookError: return "Hook unavailable";
        case Changed: return "Game data changed";
    }
    return "Unavailable";
}

void logLine(const char* line, int level = KEROSENE_LOG_INFO) {
    char text[512];
    snprintf(text, sizeof text, "nofilter: %s", line);
    g_api->log(g_api->context, level, text);
}

void status(void*, char* out, uint32_t cap) { snprintf(out, cap, "%s", statusText(g.status)); }

void setStatus(State state) {
    if (state == g.status) return;
    g.status = state;
    if (state >= Unsupported) {
        nfReleaseV1();
        logLine(statusText(state), KEROSENE_LOG_WARNING);
        g_api->notify(g_api->context, statusText(state));
    } else if (state == Active || state == Off || state == Original) logLine(statusText(state));
}

void refresh() {
    // Coalesce held slider changes into one log entry per filter once settled.
    g.logIn = g.status == Active ? .5 : 0;
    g.pollIn = 0;
    g.dirty = true;
    g.reportIn = 2;
    if (!g.on || g.comparing || g.settings.original()) {
        nfReleaseV1();
        setStatus(!g.on ? Off : g.comparing ? Comparing : Original);
    }
}

void onEnable(void*, int32_t value) {
    g.on = value != 0;
    if (g.on) g.checkIn = 0;
    g.pressed = false;
    g.comparing = false;
    g_api->item_set_toggle(g_api->context, g.compare, 0);
    refresh();
}

void onEffectsOff(void*, const KeroEventV1*) {
    g_api->item_set_toggle(g_api->context, g.master, 0);
    onEnable(nullptr, 0);
}

void onCompare(void*, int32_t value) {
    g.comparing = g.on && value != 0;
    g_api->item_set_toggle(g_api->context, g.compare, g.comparing);
    if (!g.on) return;
    logLine(g.comparing ? "Comparing with the game's own filters" : "Returning to your settings");
    refresh();
}

void onStrength(void* user, float percent) {
    if (!std::isfinite(percent)) return;
    g.settings.keep[*static_cast<int*>(user)] = std::clamp(percent / 100.f, 0.f, 1.f);
    refresh();
}

void onKey(void*, const char* text) {
    int vk = parseKey(text);
    if (vk < 0) g_api->notify(g_api->context, "Unknown key. Keeping the previous one.");
    else {
        g.vk = vk;
        snprintf(g.settings.key, sizeof g.settings.key, "%s", vk ? text : "");
    }
    g_api->item_set_text(g_api->context, g.key, g.vk ? g.settings.key : "NONE");
}

void applySettings(const Settings& settings) {
    g.settings = settings;
    g.vk = parseKey(settings.key);
    for (int i = 0; i < Groups; ++i)
        g_api->item_set_float(g_api->context, g.sliders[i], settings.keep[i] * 100.f);
    g_api->item_set_text(g_api->context, g.key, g.vk ? settings.key : "NONE");
    refresh();
}

void onReset(void*) { applySettings(Settings{}); }

// ViceHook delivers focused key transitions on the script thread. Only the
// Kerosene tick calls the API, including when a key closes the menu.
void keyEvent(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDown, BOOL up) {
    if (g.on && !g.menuOpen && !wasDown && !up && g.vk && key == DWORD(g.vk)) g.pressed = true;
}

// The optional file is small and read only when its modification time changes.
// Saved menu values are delivered by Kerosene before our first tick.
void checkFile() {
    if (!*g.file) return;
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (!GetFileAttributesExW(g.file, GetFileExInfoStandard, &info)) {
        g.stamp = {};
        return;
    }
    if (!CompareFileTime(&info.ftLastWriteTime, &g.stamp)) return;
    char data[4096];
    if (info.nFileSizeHigh || info.nFileSizeLow > sizeof data) {
        g.stamp = info.ftLastWriteTime;
        logLine("Ignoring nofilter.ini over 4 KiB", KEROSENE_LOG_WARNING);
        return;
    }
    HANDLE file = CreateFileW(g.file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD size = 0;
    bool ok = ReadFile(file, data, sizeof data, &size, nullptr) && size == info.nFileSizeLow;
    CloseHandle(file);
    if (!ok) return;
    g.stamp = info.ftLastWriteTime;
    Settings next = g.settings;
    if (parseSettings({data, size}, next)) {
        applySettings(next);
        logLine("Loaded nofilter.ini");
    } else logLine("Invalid nofilter.ini, keeping the previous settings", KEROSENE_LOG_WARNING);
}

void logSettings() {
    for (int i = 0; i < Groups; ++i) {
        char line[128];
        snprintf(line, sizeof line, "%s keeps %.2f%%", filters[i].setting, 100. * g.settings.keep[i]);
        logLine(line);
    }
}

void report(const Sample& sample) {
    int n = 0;
    char line[384] = {};
    for (unsigned i = 0; i < varCount; ++i) {
        const auto& v = variables[i];
        float raw = sample.game[i];
        if (g.settings.keep[v.group] != 0 || !std::isfinite(raw) || std::fabs(raw - v.neutral) < .005f) continue;
        size_t len = strlen(line);
        snprintf(line + len, sizeof line - len, "%s%s %.2f", n ? ", " : "Game values: ",
                 strncmp(v.name, "postfx_", 7) ? v.name : v.name + 7, raw);
        if (++n == 4) {
            logLine(line);
            n = 0;
            *line = 0;
        }
    }
    if (n) logLine(line);
}

void onTick(void*, double dt) {
    void* ctx = g_api->context;
    g.menuOpen = (g_api->get_state(ctx) & KEROSENE_STATE_MENU_OPEN) != 0;
    if ((g.on || g.menuOpen) && (g.checkIn -= dt) <= 0) {
        checkFile();
        g.checkIn = 1;
    }
    if (g.pressed && g.on && !g.menuOpen) {
        onCompare(nullptr, !g.comparing);
        g_api->notify(ctx, g.comparing ? "Game filters" : "No Filter settings");
    }
    g.pressed = false;
    if (!g.on || g.comparing || g.settings.original()) return;
    if (g.status == Active) {
        g.reportIn -= dt;
        g.logIn -= dt;
    }
    if ((g.pollIn -= dt) > 0) return;
    g.pollIn = .1;
    Sample sample{};
    State state = g_api->game_build == build ?
        nfApplyV1(getGameBase(), g.settings.keep, g.reportIn <= 0 ? &sample : nullptr) : Unsupported;
    setStatus(state);
    if (state != Active) return;
    if (g.dirty && g.logIn <= 0) {
        logSettings();
        g.dirty = false;
    }
    if (g.reportIn <= 0) {
        report(sample);
        g.reportIn = 300;
    }
}

bool save(KeroItem item) {
    return item && g_api->item_set_saved(g_api->context, item, 1) == KEROSENE_OK;
}

bool createMenu() {
    void* c = g_api->context;
    auto page = g_api->menu_create(c, "No Filter");
    if (!page) return false;
    g.master = g_api->add_toggle(c, page, "Enable No Filter",
        "Apply the strengths below. Turn off to give all five effects back to the game.", 0, onEnable, nullptr);
    if (!save(g.master) || !g_api->add_info(c, page, "Status",
        "Supports game build 1.0.2.1. Check ViceHook.log if unavailable.", status, nullptr)) return false;
    g.compare = g_api->add_toggle(c, page, "Compare with Game",
        "Temporarily use the game's own filters. Press the compare key again to return.", 0, onCompare, nullptr);
    if (!g.compare || !g_api->add_header(c, page, "Amount to keep")) return false;
    for (int i = 0; i < Groups; ++i) {
        g.sliders[i] = g_api->add_float(c, page, filters[i].label, filters[i].description,
            g.settings.keep[i] * 100.f, 0, 100, 1, "%.1f%%", onStrength, &groupIds[i]);
        if (!save(g.sliders[i])) return false;
    }
    g.key = g_api->add_text_input(c, page, "Compare Key",
        "A keyboard key such as U, F9 or NUMPAD1. Enter NONE to disable the shortcut.",
        "Compare key (NONE to disable)", "U", onKey, nullptr);
    return save(g.key) && g_api->add_action(c, page, "Reset No Filter",
        "Remove vignette and tint, leave the other effects alone and restore U.", onReset, nullptr) &&
        g_api->subscribe(c, KEROSENE_EVENT_EFFECTS_OFF, onEffectsOff, nullptr) > 0 &&
        g_api->register_tick(c, onTick, nullptr) == KEROSENE_OK;
}
} // namespace

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    if (!out || out->size < sizeof *out) return KEROSENE_BAD_ARG;
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 1;
    out->flags = 0;
    snprintf(out->id, sizeof out->id, "io.github.artinmirzay.nofilter");
    snprintf(out->name, sizeof out->name, "No Filter");
    snprintf(out->version, sizeof out->version, "0.1.0");
    return KEROSENE_OK;
}

KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!api || api->abi_major != KEROSENE_ADDON_ABI_MAJOR || api->abi_minor < 1 ||
        !KEROSENE_API_HAS(api, item_set_saved)) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    g = Menu{};
    if (!createMenu()) {
        g_api = nullptr;
        return KEROSENE_ERROR;
    }
    char dir[2048];
    if (api->get_data_dir(api->context, dir, sizeof dir) == KEROSENE_OK) {
        int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, dir, -1, g.file, 1000);
        if (n) wcscpy(g.file + n - 1, L"nofilter.ini");
        else *g.file = 0;
    }
    keyboardHandlerRegister(keyEvent);
    return KEROSENE_OK;
}

KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown() {
    if (!g_api) return;
    nfReleaseV1();
    keyboardHandlerUnregister(keyEvent);
    g_api = nullptr;
}
}

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_DETACH && !reserved && g_api) nfReleaseV1();
    return TRUE;
}
