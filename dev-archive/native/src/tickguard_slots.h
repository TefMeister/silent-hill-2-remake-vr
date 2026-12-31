// tickguard_slots.h -- the pure part of tickguard.cpp (SH2-145): one entry of a class's function table pointed at a stand-in, only when it
// holds the function this was found with. No game, no UEVR: tests/tickguard_test.cpp runs it.
#pragma once

#include <windows.h>

#include <cstdint>

namespace sh2vr::tickguard_slots {

// A tick as both guarded routines take it: the object in rcx, the frame's time in xmm1, two more values that are handed on untouched
// (the character's own tick uses only the first two; a component's tick uses all four).
using Tick = void (*)(void* self, float delta, uintptr_t third, uintptr_t fourth);

// `slot` holds `expect` -> it holds `to` afterwards (one 8-byte store; the table's page is made writable for it and put back). Anything
// else in the slot: nothing is touched.
inline bool point(void** slot, void* expect, void* to) {
    __try {
        if (*slot != expect) return false;
        DWORD old = 0;
        if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
        InterlockedExchangePointer(slot, to);
        VirtualProtect(slot, sizeof(void*), old, &old);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

} // namespace sh2vr::tickguard_slots
