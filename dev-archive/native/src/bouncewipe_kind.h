// bouncewipe_kind.h -- the pure part of bouncewipe.cpp (SH2-082): what a picture description says, which of the engine's two wipes fits
// its number format, and whether a making call is the one this was found in. No game, no UEVR: tests/bouncewipe_test.cpp runs it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sh2vr::bouncewipe_kind {

// A picture description as the engine's making function takes it (read at exe + 0x35A8F04 .. 0x35A8F46, where the time blend fills one
// in field by field): flags at + 0, the size at + 0x20 (two 32-bit numbers), the number format in the byte at + 0x2E.
constexpr size_t DESC_EXTENT = 0x20, DESC_FORMAT = 0x2E;

enum class Kind { LEAVE, FLOAT, WHOLE };   // LEAVE = a format this was not written for: the picture is made as the game asked, nothing more

// The formats the bounce light's thirty pictures have in this game version (the byte each making call sets, dev-archive/recon/
// 2026-12-31-bounce-light/sites.py), sorted by which wipe the engine itself would use: its float wipe (exe + 0x4029F70) or its
// whole-number wipe (exe + 0x4029F90). A float wipe on a whole-number picture is not defined, so anything unknown is left alone.
constexpr Kind kind_of(uint8_t format) {
    switch (format) {
        case 0x01:   // four 32-bit floats (the probes' positions)
        case 0x03:   // one byte 0..1
        case 0x09:   // on Direct3D the small 11/11/10-bit floats too (the two side light pictures; corrected 2027-01-01, it said "three half floats")
        case 0x0A:   // four half floats
        case 0x0D:   // one 32-bit float
        case 0x12:   // 10-10-10-2 (the bent normal)
        case 0x15:   // one half float
        case 0x1A:   // 11-11-10 floats
        case 0x28:   // two bytes 0..1 (the probes' normals)
        case 0x47:   // one byte 0..1 (the frame count, the moving marks)
            return Kind::FLOAT;
        case 0x1C:   // one 32-bit whole number (the probes' depth, the trace hits)
        case 0x20:   // one 16-bit whole number (the probes' speed, the ray list)
        case 0x39:   // one 8-bit whole number (the tile classes)
            return Kind::WHOLE;
        default:
            return Kind::LEAVE;
    }
}

inline uint8_t format_of(const uint64_t* description) { return reinterpret_cast<const uint8_t*>(description)[DESC_FORMAT]; }
inline void extent_of(const uint64_t* description, int32_t& w, int32_t& h) {
    std::memcpy(&w, reinterpret_cast<const uint8_t*>(description) + DESC_EXTENT, 4);
    std::memcpy(&h, reinterpret_cast<const uint8_t*>(description) + DESC_EXTENT + 4, 4);
}

// `call` = the E8 byte of a making call. The bytes in front of it must be the ones it was found with, and its four bytes must lead
// to `make` (the making function) or to `stub` (ours, when it is already stood in).
inline bool as_found(const uint8_t* call, const uint8_t* before, size_t before_n, const uint8_t* make, const uint8_t* stub) {
    if (std::memcmp(call - before_n, before, before_n) != 0 || call[0] != 0xE8) return false;
    int32_t rel = 0;
    std::memcpy(&rel, call + 1, 4);
    const uint8_t* to = call + 5 + rel;
    return to == make || (stub != nullptr && to == stub);
}

// The request the engine's "write handle for a picture" function takes (exe + 0xFB1320), as the engine itself fills it right before
// its own wipes (exe + 0x359EDE1 .. 0x359EE0D): one byte copied from the picture (+ 0x67), then noughts, the picture at + 8.
// Packed: the engine writes the 32-bit nought at + 2 (exe + 0x359EDFF), where a compiler left to itself would not put it
// (tests/bouncewipe_test.cpp caught exactly that, 2026-12-31).
#pragma pack(push, 1)
struct HandleAsk { uint8_t from_picture; uint8_t zero1; uint32_t zero2; uint8_t zero3; uint8_t pad; void* picture; };
#pragma pack(pop)
static_assert(sizeof(HandleAsk) == 16, "the request is 16 bytes");
constexpr size_t PICTURE_BYTE = 0x67;
inline HandleAsk handle_ask(void* picture) {
    HandleAsk a{};
    a.from_picture = static_cast<const uint8_t*>(picture)[PICTURE_BYTE];
    a.picture = picture;
    return a;
}

} // namespace sh2vr::bouncewipe_kind
