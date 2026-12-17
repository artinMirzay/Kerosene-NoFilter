// No Filter for Kerosene. The post-update logic and data layout follow VISE's
// core/src/{core_dll,timecycle_vars}.cpp (MIT). Only build 1.0.2.1 is known.
#define NF_BACKEND
#include "timecycle.h"
#include "profile.h"
#include <windows.h>
#include <MinHook.h>
#include <atomic>

namespace nf {
namespace {
static_assert(sizeof(void*) == 8 && sizeof(Name) == 8);
static_assert(std::atomic<float>::is_always_lock_free);
using Update = uint64_t (*)(void*);
struct Game {
    uint8_t* base;
    uint8_t* update;
    float* frame;
    Name* volatile* names;
    volatile uint16_t* count;
    Name* table;
    uint16_t size;
    Slots slots;
};

Game g_game{};
std::atomic<State> g_state{Off};
std::atomic<Update> g_original{nullptr};
std::atomic<uint64_t> g_until{0}, g_lastFrame{0};
std::atomic<float> g_keep[Groups]{}, g_gameValue[varCount]{};

bool readLocal(const void* ptr, void* dest, size_t size) {
    SIZE_T got;
    return ReadProcessMemory(GetCurrentProcess(), ptr, dest, size, &got) && got == size;
}

// The mapped title can be a DLL under a compatibility layer. Use only the
// image ViceHook identified, and only its committed, readable code sections.
bool validRange(const uint8_t* ptr, size_t length, bool code) {
    const auto* end = ptr + length;
    while (ptr < end) {
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(ptr, &m, sizeof m) || m.State != MEM_COMMIT ||
            (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || m.AllocationBase != g_game.base)
            return false;
        const DWORD allowed = code ? PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY
                                   : PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        if (!(m.Protect & allowed)) return false;
        ptr = static_cast<uint8_t*>(m.BaseAddress) + m.RegionSize;
    }
    return true;
}

template<class T> T* dataAt(uint32_t pos, unsigned extra = 0) {
    int32_t displacement;
    if (!readLocal(g_game.base + pos, &displacement, sizeof displacement)) return nullptr;
    auto rva = relative(pos, displacement, extra, sizeof(T));
    if (!rva || rva % alignof(T) || !validRange(g_game.base + rva, sizeof(T), false)) return nullptr;
    return reinterpret_cast<T*>(g_game.base + rva);
}

State locate() {
    auto base = g_game.base;
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 nt{};
    if (!readLocal(base, &dos, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew < 0 || dos.e_lfanew > 0x10000 ||
        !readLocal(base + dos.e_lfanew, &nt, sizeof nt) || nt.Signature != IMAGE_NT_SIGNATURE ||
        nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 || nt.FileHeader.TimeDateStamp != build ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC || nt.OptionalHeader.SizeOfImage != imageSize ||
        nt.FileHeader.SizeOfOptionalHeader != sizeof nt.OptionalHeader || nt.FileHeader.NumberOfSections > 96)
        return Unsupported;

    uint32_t update = 0, apply = 0, reg = 0;
    auto sections = base + dos.e_lfanew + sizeof nt;
    for (unsigned i = 0; i < nt.FileHeader.NumberOfSections; ++i) {
        IMAGE_SECTION_HEADER s{};
        if (!readLocal(sections + i * sizeof s, &s, sizeof s)) return NoMatch;
        if (!(s.Characteristics & IMAGE_SCN_MEM_EXECUTE) || !(s.Characteristics & IMAGE_SCN_CNT_CODE)) continue;
        uint32_t rva = s.VirtualAddress, len = s.Misc.VirtualSize;
        if (!rva || rva >= imageSize || len > imageSize - rva || !validRange(base + rva, len, true))
            return NoMatch;
        if (!findUnique(base + rva, len, rva, updatePattern, update) ||
            !findUnique(base + rva, len, rva, applyPattern, apply) ||
            !findUnique(base + rva, len, rva, registerPattern, reg))
            return NoMatch;
    }
    if (!update || !apply || !reg) return NoMatch;
    g_game.update = base + update;
    g_game.frame = dataAt<float>(apply + frameOwnerOffset, frameOffset);
    g_game.names = dataAt<Name*>(reg + namesOffset);
    g_game.count = dataAt<uint16_t>(reg + countOffset);
    if (!g_game.frame || !g_game.names || !g_game.count) return InvalidData;
    return Waiting;
}

// On the script thread, once, after the game has populated its name table.
State resolveSlots() {
    auto& g = g_game;
    g.size = *g.count;
    g.table = *g.names;
    if (!g.size || !g.table) return Waiting;
    static Name names[maxNames];
    if (g.size > maxNames || !readLocal(g.table, names, g.size * sizeof(Name)) ||
        !g.slots.resolve(names, g.size)) return InvalidData;
    uint32_t last = 0;
    for (uint32_t slot : g.slots.index) if (slot > last) last = slot;
    auto frame = reinterpret_cast<uint8_t*>(g.frame);
    size_t bytes = (last + 1) * sizeof(float);
    if (frame > g.base + imageSize - bytes || !validRange(frame, bytes, false)) return InvalidData;
    if (*g.count != g.size || *g.names != g.table) return Changed;
    return Installing;
}

uint64_t afterWeather(void* self) {
    auto result = g_original.load()(self);
    uint64_t until = g_until.load();
    if (!until) return result;
    uint64_t now = GetTickCount64();
    if (now >= until || g_state.load() != Active) return result;

    const auto& g = g_game;
    if (*g.count != g.size || *g.names != g.table) {
        g_state.store(Changed);
        return result;
    }
    // Read the freshly computed result each update. No backup from a previous
    // weather state, no gradual multiplication of a previously held value.
    float keep[Groups];
    for (unsigned i = 0; i < Groups; ++i) keep[i] = g_keep[i].load(std::memory_order_relaxed);
    for (unsigned i = 0; i < varCount; ++i) {
        const auto& v = variables[i];
        float strength = keep[v.group];
        if (strength == 1) continue;
        float& cell = g.frame[g.slots.index[i]];
        float raw = cell;
        g_gameValue[i].store(raw, std::memory_order_relaxed);
        if (std::isfinite(raw)) cell = blend(raw, v.neutral, strength);
    }
    g_lastFrame.store(now, std::memory_order_release);
    return result;
}

DWORD WINAPI scan(void*) {
    g_state.store(locate());
    return 0;
}

DWORD WINAPI install(void*) {
    auto target = g_game.update;
    void* original = nullptr;
    // Refuse to chain onto a different mod's replacement of this function.
    if (!matches(target, updatePattern) || MH_Initialize() != MH_OK ||
        MH_CreateHook(target, reinterpret_cast<void*>(&afterWeather), &original) != MH_OK) {
        g_state.store(HookError);
        return 0;
    }
    g_original.store(reinterpret_cast<Update>(original));
    if (!matches(target, updatePattern) || MH_EnableHook(target) != MH_OK) {
        MH_RemoveHook(target);
        g_state.store(HookError);
        return 0;
    }
    g_state.store(Active);
    return 0;
}
} // namespace

NF_API State nfApplyV1(void* game, const float* keep, Sample* sample) {
    if (!game || !keep) {
        nfReleaseV1();
        return Unsupported;
    }
    State state = g_state.load();
    if (state == Off) {
        // ViceHook unloads ASIs on Insert. Keep only the small timecycle
        // library resident so neither a worker nor the hook can be unmapped.
        HMODULE module;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                                reinterpret_cast<LPCWSTR>(&g_game), &module)) return HookError;
        g_game.base = static_cast<uint8_t*>(game);
        g_state.store(Locating);
        if (!QueueUserWorkItem(scan, nullptr, WT_EXECUTEDEFAULT)) g_state.store(HookError);
        return g_state.load();
    }
    if (game != g_game.base) {
        nfReleaseV1();
        return Changed;
    }
    if (state == Waiting) {
        state = resolveSlots();
        g_state.store(state);
        if (state == Installing && !QueueUserWorkItem(install, nullptr, WT_EXECUTEDEFAULT)) {
            g_state.store(HookError);
            return HookError;
        }
        return state;
    }
    if (state != Active) return state;

    for (unsigned i = 0; i < Groups; ++i) g_keep[i].store(keep[i], std::memory_order_relaxed);
    const auto now = GetTickCount64();
    g_until.store(now + 3000); // fail open if the UI stops ticking without a shutdown callback
    const auto frame = g_lastFrame.load();
    if (!frame || frame + 3000 < now) return Pending;
    if (sample) {
        for (unsigned i = 0; i < varCount; ++i) sample->game[i] = g_gameValue[i].load(std::memory_order_relaxed);
    }
    return Active;
}

NF_API void nfReleaseV1() {
    g_until.store(0);
    g_lastFrame.store(0);
}
} // namespace nf
