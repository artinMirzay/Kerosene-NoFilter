// Minimal test image with inert profile data. The patterns are never executed.
// This only checks identification, address arithmetic, slot mapping and hook setup.
#pragma once
#include "filters.h"
#include "profile.h"
#include <windows.h>
#include <cassert>
using namespace nf;

struct Fixture {
    uint8_t* base;
    Name table[varCount]{};
    Name** names;
    uint16_t* count;
    float* frame;
    template<size_t N> void put(int at, const int16_t (&pattern)[N]) {
        for (size_t i = 0; i < N; ++i) base[at+i] = pattern[i] < 0 ? 0 : uint8_t(pattern[i]);
    }
    void relativeAt(int at, int to) {
        int32_t delta = to - at - 4;
        std::memcpy(base + at, &delta, sizeof delta);
    }
    Fixture(bool duplicate = false, bool wrongBuild = false) {
        base = static_cast<uint8_t*>(VirtualAlloc(nullptr, imageSize, MEM_RESERVE, PAGE_READWRITE));
        assert(base && VirtualAlloc(base, 0x20000, MEM_COMMIT, PAGE_READWRITE));
        auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        dos->e_magic = IMAGE_DOS_SIGNATURE;
        dos->e_lfanew = 256;
        auto nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + 256);
        nt->Signature = IMAGE_NT_SIGNATURE;
        nt->FileHeader.Machine = IMAGE_FILE_MACHINE_AMD64;
        nt->FileHeader.TimeDateStamp = wrongBuild ? 1 : build;
        nt->FileHeader.SizeOfOptionalHeader = sizeof nt->OptionalHeader;
        nt->FileHeader.NumberOfSections = 1;
        nt->OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC;
        nt->OptionalHeader.SizeOfImage = imageSize;
        auto code = IMAGE_FIRST_SECTION(nt);
        code->VirtualAddress = 0x1000;
        code->Misc.VirtualSize = 0x1000;
        code->Characteristics = IMAGE_SCN_CNT_CODE | IMAGE_SCN_MEM_EXECUTE | IMAGE_SCN_MEM_READ;
        put(0x1100, updatePattern);
        put(0x1200, applyPattern);
        put(0x1300, registerPattern);
        if (duplicate) put(0x1400, updatePattern);
        relativeAt(0x1200 + frameOwnerOffset, 0x8000 - frameOffset);
        relativeAt(0x1300 + namesOffset, 0x4100);
        relativeAt(0x1300 + countOffset, 0x4200);
        names = reinterpret_cast<Name**>(base + 0x4100);
        count = reinterpret_cast<uint16_t*>(base + 0x4200);
        frame = reinterpret_cast<float*>(base + 0x8000);
        *names = table;
        *count = varCount;
        for (unsigned i = 0; i < varCount; ++i)
            table[varCount - 1 - i] = {hashName(variables[i].name), i * 2};
        DWORD old;
        assert(VirtualProtect(base + 0x1000, 0x1000, PAGE_EXECUTE_READ, &old));
    }
};
