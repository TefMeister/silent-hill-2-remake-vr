// steadyroof.cpp -- see steadyroof.h.
#include "steadyroof.h"

#include <cstring>

#include "common.h"
#include "settings.h"

namespace sh2vr::steadyroof {
namespace {

struct Fns {
    bool tried = false, ok = false;
    API::UObject* kismet = nullptr;
    API::UFunction* trace = nullptr;
    int size = 0, o_ctx = 0, o_start = 0, o_end = 0, o_complex = 0, o_ignore_self = 0, o_ret = 0;
    uint8_t m_complex = 1, m_ignore_self = 1, m_ret = 1;
} g_fn;

uint8_t mask_of(API::FProperty* p) { const uint32_t m = ((API::FBoolProperty*)p)->get_byte_mask(); return (uint8_t)(m != 0 ? m : 1); }

bool find_fns() {
    if (g_fn.tried) return g_fn.ok;
    Fns& f = g_fn;
    f.kismet = ue::cdo(L"Class /Script/Engine.KismetSystemLibrary");
    if (f.kismet == nullptr) return false;   // not loaded yet: ask again
    f.tried = true;
    f.trace = f.kismet->get_class()->find_function(L"LineTraceSingle");
    if (f.trace == nullptr) { LOGW("%s steadyroof: the game's line function is missing: the roof cannot be asked", TAG); return false; }
    auto* p_ctx = f.trace->find_property(L"WorldContextObject"); auto* p_start = f.trace->find_property(L"Start"); auto* p_end = f.trace->find_property(L"End");
    auto* p_cx = f.trace->find_property(L"bTraceComplex"); auto* p_is = f.trace->find_property(L"bIgnoreSelf"); auto* p_ret = f.trace->find_property(L"ReturnValue");
    if (!p_ctx || !p_start || !p_end || !p_cx || !p_is || !p_ret) { LOGW("%s steadyroof: a parameter of the line function is missing: the roof cannot be asked", TAG); return false; }
    f.size = f.trace->get_properties_size();
    f.o_ctx = p_ctx->get_offset(); f.o_start = p_start->get_offset(); f.o_end = p_end->get_offset();
    f.o_complex = p_cx->get_offset(); f.m_complex = mask_of(p_cx);
    f.o_ignore_self = p_is->get_offset(); f.m_ignore_self = mask_of(p_is);
    f.o_ret = p_ret->get_offset(); f.m_ret = mask_of(p_ret);
    if (f.size <= 0 || f.size > 1024) { LOGW("%s steadyroof: unexpected parameter size %d: the roof cannot be asked", TAG, f.size); return false; }
    f.ok = true;
    return true;
}

bool meets(API::UObject* pawn, const double a[3], const double b[3]) {
    alignas(16) uint8_t buf[1024];
    std::memset(buf, 0, (size_t)g_fn.size);
    std::memcpy(buf + g_fn.o_ctx, &pawn, sizeof pawn);
    std::memcpy(buf + g_fn.o_start, a, 24);
    std::memcpy(buf + g_fn.o_end, b, 24);
    buf[g_fn.o_complex] |= g_fn.m_complex;           // the drawn triangles: a roof that is only drawn still counts
    buf[g_fn.o_ignore_self] |= g_fn.m_ignore_self;   // James himself is never a roof
    g_fn.kismet->process_event(g_fn.trace, buf);     // channel 0 = visibility, no debug drawing, nothing else ignored
    return (buf[g_fn.o_ret] & g_fn.m_ret) != 0;
}

} // namespace

int line(API::UObject* pawn, const ue::Vec3& from, const ue::Vec3& to) {
    if (pawn == nullptr || !ue::alive(pawn) || !find_fns()) return -1;
    const double a[3] = {from.x, from.y, from.z}, b[3] = {to.x, to.y, to.z};
    return meets(pawn, a, b) ? 1 : 0;
}

bool look(API::UObject* pawn, const ue::Vec3& from, int& hits, int& walls) {
    hits = 0; walls = 0;
    if (pawn == nullptr || !ue::alive(pawn) || !find_fns()) return false;
    const double up = settings::STEADYLIGHT_ROOF_REACH_CM, out = up * settings::STEADYLIGHT_ROOF_LEAN;
    const double a[3] = {from.x, from.y, from.z};
    const double side[RAYS][2] = {{0, 0}, {out, 0}, {-out, 0}, {0, out}, {0, -out}};
    for (const auto& s : side) {
        const double b[3] = {from.x + s[0], from.y + s[1], from.z + up};
        if (meets(pawn, a, b)) ++hits;
    }
    const double w = settings::STEADYLIGHT_WALL_REACH_CM;
    const double level[WALLS][2] = {{w, 0}, {-w, 0}, {0, w}, {0, -w}};
    for (const auto& s : level) {
        const double b[3] = {from.x + s[0], from.y + s[1], from.z};
        if (meets(pawn, a, b)) ++walls;
    }
    return true;
}

} // namespace sh2vr::steadyroof
