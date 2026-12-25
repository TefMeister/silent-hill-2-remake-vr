// hitchstat_test.cpp -- the sums behind hitchlog.cpp (src/hitchstat.h, SH2-064) and the places it listens at (src/devicetable.h) against
// the Windows SDK's own function table. Run by tests/run.sh. No game.
#define CINTERFACE
#include <windows.h>
#include <d3d12.h>
#undef CINTERFACE

#include <cmath>
#include <cstddef>
#include <cstdio>

#include "../src/devicetable.h"
#include "../src/hitchstat.h"

using namespace sh2vr;
using namespace sh2vr::hitchstat;

static_assert(offsetof(ID3D12Device2Vtbl, CreateGraphicsPipelineState) == devicetable::GRAPHICS_PROGRAM * sizeof(void*));
static_assert(offsetof(ID3D12Device2Vtbl, CreateComputePipelineState) == devicetable::COMPUTE_PROGRAM * sizeof(void*));
static_assert(offsetof(ID3D12Device2Vtbl, CreateCommittedResource) == devicetable::COMMITTED * sizeof(void*));
static_assert(offsetof(ID3D12Device2Vtbl, CreateHeap) == devicetable::HEAP * sizeof(void*));
static_assert(offsetof(ID3D12Device2Vtbl, CreatePlacedResource) == devicetable::PLACED * sizeof(void*));
static_assert(offsetof(ID3D12Device2Vtbl, CreateReservedResource) == devicetable::RESERVED * sizeof(void*));
static_assert(offsetof(ID3D12Device2Vtbl, CreatePipelineState) == devicetable::STREAM_PROGRAM * sizeof(void*));

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static Frame frame(float ms, unsigned programs = 0, float took = 0.0f, unsigned memory = 0) { Frame f; f.ms = ms; f.n[PROGRAMS] = programs; f.took[PROGRAMS] = took; f.n[MEMORY] = memory; return f; }
static bool near_to(float a, float b) { return std::fabs(a - b) < 0.05f; }

int main() {
    Stat s;
    for (int i = 0; i < 10; ++i) check(!s.add(frame(13.9f), 20, 1000), "an ordinary frame is not long");
    check(!s.add(frame(13.9f, 1, 9.0f), 20, 1000), "the frame that makes a program is itself in time");
    check(s.add(frame(27.8f), 20, 1000), "the one after it is long");
    check(s.longs == 1 && s.with_long[PROGRAMS] == 1, "and the program made just before counts for it");
    check(s.window().n[PROGRAMS] == 1 && near_to(s.window().took[PROGRAMS], 9.0f) && near_to(s.window().ms, 27.8f), "its window says so");
    s.add(frame(13.9f), 20, 1000);                                        // two behind the program: still in its window
    check(s.with_other[PROGRAMS] == 2, "the ordinary frames around it are counted the same way");
    check(s.add(frame(30.0f), 20, 1000) && s.with_long[PROGRAMS] == 1, "three behind: no longer its fault");
    check(near_to(s.share_long(PROGRAMS), 50.0f), "half the long frames had a program");
    check(near_to(s.share_other(PROGRAMS), 100.0f * 2 / 12), "2 of the 12 ordinary ones");
    check(near_to(s.worst, 30.0f) && s.frames == 14, "the worst and the count");
    check(!s.add(frame(5000.0f, 40), 20, 1000) && s.frames == 14, "a load of five seconds is no hitch");
    check(!s.add(frame(13.9f, 0, 0, 3), 20, 1000) && s.with_other[MEMORY] == 1 && s.with_other[PROGRAMS] == 3, "but what it made is still just before the next frame");
    s.clear();
    check(s.frames == 0 && s.longs == 0 && s.share_long(PROGRAMS) == 0.0f && s.share_other(PROGRAMS) == 0.0f, "cleared: no division by nothing");
    check(s.add(frame(25.0f), 20, 1000) && s.with_long[MEMORY] == 1, "the last frames are kept over a clear");
    std::printf("hitchstat: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
