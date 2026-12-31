// bouncewipe_test.cpp -- the pure part of bouncewipe.cpp (SH2-082): a description filled the way the engine fills one, which wipe fits which
// number format, the check of a making call, the handle request's layout, and the table of calls. Run by tests/run.sh. No game.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <set>

#include "../src/bouncewipe_kind.h"
#include "../src/bouncewipe_sites.h"

namespace k = sh2vr::bouncewipe_kind;
namespace s = sh2vr::bouncewipe_sites;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    // a description as the time blend fills it (exe + 0x35A8F04 on): flags, 16 bytes, a number, nought, the size, 0x10001, format word, a mask
    uint64_t desc[8] = {};
    auto* d = reinterpret_cast<uint8_t*>(desc);
    const uint64_t flags = 0x20008; std::memcpy(d, &flags, 8);
    const int32_t w = 4224, h = 2240; std::memcpy(d + 0x20, &w, 4); std::memcpy(d + 0x24, &h, 4);
    const uint32_t a = 0x10001, fmt = 0xA0101; std::memcpy(d + 0x28, &a, 4); std::memcpy(d + 0x2C, &fmt, 4);
    check(k::format_of(desc) == 0x0A, "the format byte of 0xA0101 is 0x0A");
    int32_t gw = 0, gh = 0; k::extent_of(desc, gw, gh);
    check(gw == w && gh == h, "the size is read back");
    const uint32_t fmt2 = 0x470101; std::memcpy(d + 0x2C, &fmt2, 4);
    check(k::format_of(desc) == 0x47, "the format byte of 0x470101 is 0x47");

    // every format the thirty calls set (sites.py's list), and some this was not written for
    for (uint8_t f : {0x01, 0x03, 0x09, 0x0A, 0x0D, 0x12, 0x15, 0x1A, 0x28, 0x47}) check(k::kind_of(f) == k::Kind::FLOAT, "a float format gets the float wipe");
    for (uint8_t f : {0x1C, 0x20, 0x39}) check(k::kind_of(f) == k::Kind::WHOLE, "a whole-number format gets the whole-number wipe");
    for (uint8_t f : {0x00, 0x02, 0x0B, 0x1D, 0x21, 0x22, 0x2F, 0x3C, 0x44, 0xFF}) check(k::kind_of(f) == k::Kind::LEAVE, "an unknown format is left alone");

    // a making call: eight bytes before, E8, four bytes that lead to the making function
    uint8_t code[64] = {};
    const uint8_t before[8] = {0x00, 0xC7, 0x45, 0x9C, 0x01, 0x01, 0x09, 0x00};
    uint8_t* call = code + 16;
    std::memcpy(call - 8, before, 8);
    const uint8_t* make = code + 40; const uint8_t* stub = code + 50;
    auto point = [&](const uint8_t* to) { call[0] = 0xE8; const int32_t r = static_cast<int32_t>(to - (call + 5)); std::memcpy(call + 1, &r, 4); };
    point(make);
    check(k::as_found(call, before, 8, make, nullptr), "the call as found");
    check(k::as_found(call, before, 8, make, stub), "the call as found, a stand-in known");
    point(stub);
    check(!k::as_found(call, before, 8, make, nullptr), "a call that leads elsewhere is not as found");
    check(k::as_found(call, before, 8, make, stub), "a call already stood in counts as found");
    point(make); call[-3] ^= 1;
    check(!k::as_found(call, before, 8, make, nullptr), "one changed byte in front: not as found");
    call[-3] ^= 1; call[0] = 0xE9;
    check(!k::as_found(call, before, 8, make, nullptr), "a jump is not a call");

    // the handle request: 16 bytes, the picture's own byte first, the picture at + 8
    uint8_t picture[0x80] = {}; picture[k::PICTURE_BYTE] = 0x5A;
    const k::HandleAsk ask = k::handle_ask(picture);
    check(sizeof ask == 16 && offsetof(k::HandleAsk, picture) == 8, "the request is 16 bytes with the picture at + 8");
    check(ask.from_picture == 0x5A && ask.zero1 == 0 && ask.zero2 == 0 && ask.zero3 == 0 && ask.picture == picture, "the request is filled as the engine fills it");
    check(offsetof(k::HandleAsk, zero2) == 2 && offsetof(k::HandleAsk, zero3) == 6, "the noughts sit at + 1, + 2 and + 6");

    // the table: thirty calls, 9 + 15 + 6, none twice, every one with a name; a name may serve two calls (the three final pictures)
    int per[4] = {};
    std::set<unsigned> calls;
    bool named = true, levels = true;
    for (const s::Site& site : s::SITES) {
        if (site.level < 1 || site.level > 3) { levels = false; continue; }
        ++per[site.level]; calls.insert(site.call_rva);
        named = named && site.name_rva != 0 && site.name != nullptr && site.name[0] != 0;
    }
    check(s::COUNT == 30 && per[1] == 9 && per[2] == 15 && per[3] == 6 && levels, "thirty calls: 9 full-size, 15 probe sheets, 6 trace-side");
    check(static_cast<int>(calls.size()) == s::COUNT, "no call is listed twice");
    check(named, "every call has its picture's name");

    std::printf("bouncewipe_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
