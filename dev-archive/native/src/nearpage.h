// nearpage.h -- one page of memory within reach of a 32-bit jump or call from a place in the game's code (what rdglist.cpp,
// reflprobe.cpp and reflwipe.cpp each carry a copy of; new modules use this one).
#pragma once

#include <windows.h>

#include <cstdint>

namespace sh2vr {

inline uint8_t* page_near(const uint8_t* near_to, uintptr_t reach) {
    SYSTEM_INFO si{}; GetSystemInfo(&si);
    const uintptr_t gran = si.dwAllocationGranularity, from = reinterpret_cast<uintptr_t>(near_to);
    for (int dir = 0; dir < 2; ++dir) {
        uintptr_t at = from & ~(gran - 1);
        for (uintptr_t gone = 0; gone < reach; gone += gran) {
            at = dir == 0 ? at - gran : at + gran;
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof mbi) == 0) break;
            if (mbi.State != MEM_FREE) continue;
            if (void* p = VirtualAlloc(reinterpret_cast<void*>(at), 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) return static_cast<uint8_t*>(p);
        }
    }
    return nullptr;
}

} // namespace sh2vr
