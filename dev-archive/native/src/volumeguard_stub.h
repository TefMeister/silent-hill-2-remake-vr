// volumeguard_stub.h -- the few bytes volumeguard.cpp puts in the way of one call, apart so a test can run them without the game
// (tests/volumeguard_test.cpp). Pure: no game, no UEVR.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sh2vr::volumeguard_stub {

constexpr size_t SIZE = 37;

// The call's own arguments: rcx = the manager (may be null: the crash), rdx = the point. rbx = the object that asks (the
// caller keeps it there). A manager: the real function runs, as if we were not there. None: counted, and the object's own last
// answer (one byte at rbx + flag_offset) is handed back, so the caller sees "nothing changed" and asks again next frame.
inline void write(uint8_t (&out)[SIZE], const void* real, const void* counter, uint8_t flag_offset) {
    uint8_t code[SIZE] = {
        0x48, 0x85, 0xC9,                           //  0 test rcx, rcx
        0x74, 0x0C,                                 //  3 jz   17
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,         //  5 mov  rax, the real function
        0xFF, 0xE0,                                 // 15 jmp  rax
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,         // 17 mov  rax, the counter
        0xF0, 0xFF, 0x00,                           // 27 lock inc dword [rax]
        0x0F, 0xB6, 0x43, flag_offset,              // 30 movzx eax, byte [rbx + flag_offset]
        0xC3,                                       // 34 ret
        0xCC, 0xCC,
    };
    const uint64_t r = reinterpret_cast<uint64_t>(real), c = reinterpret_cast<uint64_t>(counter);
    std::memcpy(code + 7, &r, 8);
    std::memcpy(code + 19, &c, 8);
    std::memcpy(out, code, SIZE);
}

} // namespace sh2vr::volumeguard_stub
