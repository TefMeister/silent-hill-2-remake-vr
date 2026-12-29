// endwalk_code.h -- the pure part of endwalk.cpp: is this the loop we know, and the few bytes that stand in it. No game, no UEVR:
// tests/endwalk_test.cpp runs them, inside the game's own loop when the game is on this PC. (SH2-142)
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sh2vr::endwalk_code {

// exe + 0x4C60C28: rax = the list, rcx = the place; r15 = the list's marks ("in use" bits, + 0x10 their memory when there are many, + 0x18
// how many places there are now); r14d = the end as it was when the walk began.
constexpr uint8_t LOOP[] = {
    0x48, 0x8B, 0x00,                                     //  0 mov rax, [rax]            the entries
    0x48, 0x03, 0xC9,                                     //  3 add rcx, rcx
    0x48, 0x8B, 0x1C, 0xC8,                               //  6 mov rbx, [rax + rcx * 8]  the entry at this place
    0x48, 0x85, 0xDB,                                     // 10 test rbx, rbx
    0x74, 0x1C,                                           // 13 je: next place
    0xF7, 0x43, 0x08, 0x00, 0x00, 0x00, 0x60,             // 15 test [rbx + 8], 0x60000000   THE CRASH
};
constexpr size_t SITE = 6, SITE_SIZE = 7, BACK = 13;      // what the jump stands over, and where the game goes on

inline bool as_found(const uint8_t* loop) { return std::memcmp(loop, LOOP, sizeof LOOP) == 0; }

constexpr size_t STUB_MAX = 128;

// Past the list's end as it is NOW: the walk is over (counted in *past). A place no longer in use: skipped (counted in *gone).
// Otherwise the entry, as the game had it. rdx, r8 are free there: every way on from here sets them again or makes a call.
inline size_t write_stub(uint8_t* out, const void* back, const void* over, const volatile long* past, const volatile long* gone) {
    size_t n = 0;
    auto put = [&](std::initializer_list<int> b) { for (const int x : b) out[n++] = static_cast<uint8_t>(x); };
    auto put64 = [&](const volatile void* p) { const uint64_t v = reinterpret_cast<uint64_t>(p); std::memcpy(out + n, &v, 8); n += 8; };
    auto jump = [&](const void* to) { put({0xFF, 0x25, 0, 0, 0, 0}); put64(to); };   // jmp [rip]: no register, no flag touched
    put({0x41, 0x8B, 0x57, 0x18});                        // mov edx, [r15 + 0x18]
    put({0x41, 0x89, 0xC8, 0x41, 0xD1, 0xE8});            // mov r8d, ecx; shr r8d, 1     the place
    put({0x41, 0x39, 0xD0, 0x73, 0});                     // cmp r8d, edx; jae past
    const size_t to_past = n;
    put({0x49, 0x8B, 0x57, 0x10, 0x48, 0x85, 0xD2});      // mov rdx, [r15 + 0x10]; test rdx, rdx
    put({0x49, 0x0F, 0x44, 0xD7});                        // cmove rdx, r15
    put({0x44, 0x0F, 0xA3, 0x02, 0x73, 0});               // bt [rdx], r8d; jnc gone
    const size_t to_gone = n;
    put({0x48, 0x8B, 0x1C, 0xC8, 0x48, 0x85, 0xDB});      // what stood here
    jump(back);
    out[to_past - 1] = static_cast<uint8_t>(n - to_past);
    put({0x48, 0xB8}); put64(past); put({0xF0, 0xFF, 0x00});   // mov rax, past; lock inc dword [rax]
    jump(over);
    out[to_gone - 1] = static_cast<uint8_t>(n - to_gone);
    put({0x48, 0xB8}); put64(gone); put({0xF0, 0xFF, 0x00});
    put({0x31, 0xDB});                                    // xor ebx, ebx: "no entry" (the zero flag is set for the je)
    jump(back);
    return n;
}

inline void write_site(uint8_t* out, const uint8_t* site, const uint8_t* stub) {   // the seven bytes: jmp stub; a two-byte nothing
    const int32_t rel = static_cast<int32_t>(stub - (site + 5));
    out[0] = 0xE9; std::memcpy(out + 1, &rel, 4); out[5] = 0x66; out[6] = 0x90;
}

} // namespace sh2vr::endwalk_code
