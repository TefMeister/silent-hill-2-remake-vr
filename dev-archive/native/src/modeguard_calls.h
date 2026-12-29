// modeguard_calls.h -- the pure part of modeguard.cpp: is this the call we know, and the few bytes that carry it to us. No game, no UEVR:
// tests/modeguard_test.cpp runs it. (SH2-145)
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sh2vr::modeguard_calls {

constexpr uint8_t BEHIND[] = {0x48, 0x8D, 0x88, 0xC8, 0x00, 0x00, 0x00, 0xE8};   // lea rcx, [rax + 0xC8]; call: the read without a test
constexpr size_t LIST_AT = 0xC8, NOTHING_SIZE = 0x200;                           // the zeros handed back must reach past the list

// `call` = the E8 byte. Its four bytes must lead to `real`, and the untested read must stand right behind it.
inline bool as_found(const uint8_t* call, const uint8_t* real) {
    int32_t rel = 0;
    std::memcpy(&rel, call + 1, 4);
    return call[0] == 0xE8 && call + 5 + rel == real && std::memcmp(call + 5, BEHIND, sizeof BEHIND) == 0;
}

constexpr size_t JUMP_SIZE = 12;
inline void write_jump(uint8_t* out, const void* to) {   // mov rax, to; jmp rax
    out[0] = 0x48; out[1] = 0xB8;
    const uint64_t t = reinterpret_cast<uint64_t>(to);
    std::memcpy(out + 2, &t, 8);
    out[10] = 0xFF; out[11] = 0xE0;
}

} // namespace sh2vr::modeguard_calls
