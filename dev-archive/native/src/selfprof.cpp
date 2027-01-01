// selfprof.cpp -- see selfprof.h. [compile-verified 2026-11-05] until it has run.
#include "selfprof.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <utility>
#include <vector>

#include "settings.h"

namespace sh2vr::selfprof {

namespace {
const char* const NAMES[SLOTS] = {"fire", "buttons", "holsters", "twohand", "rhbolt", "crosshair", "screenfx", "reload",
                                  "rack", "ik", "hands", "fingers", "frontgrip", "ghosthand", "bridge", "view", "xinput", "decals", "places", "guards"};
long long g_ticks[SLOTS] = {};
long long g_longest = 0;      // the longest single go since the last report: an average hides a job that runs twice a second (b232)
int g_longest_slot = 0;
double g_per_ms = 0.0;
long long g_sub[2] = {};            // the two longest single jobs inside a group since the last report
const char* g_sub_name[2] = {"", ""};

long long now() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
}

Scope::Scope(Slot s) : slot(s), t0(now()) {}
Scope::~Scope() {
    const long long t = now() - t0;
    g_ticks[slot] += t;
    if (t > g_longest) { g_longest = t; g_longest_slot = slot; }
}

Sub::Sub(const char* n) : name(n), t0(now()) {}
Sub::~Sub() {
    const long long t = now() - t0;
    if (t > g_sub[0]) { if (g_sub_name[0] != name) { g_sub[1] = g_sub[0]; g_sub_name[1] = g_sub_name[0]; } g_sub[0] = t; g_sub_name[0] = name; }
    else if (t > g_sub[1] && name != g_sub_name[0]) { g_sub[1] = t; g_sub_name[1] = name; }
}

std::string report(unsigned frames) {
    if (g_per_ms == 0.0) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); g_per_ms = (double)f.QuadPart / 1000.0; }
    if (frames == 0) frames = 1;
    std::vector<std::pair<double, int>> v;
    double total = 0.0;
    for (int i = 0; i < SLOTS; ++i) {
        const double ms = (double)g_ticks[i] / g_per_ms / frames;
        total += ms;
        v.push_back({ms, i});
        g_ticks[i] = 0;
    }
    std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    char buf[128];
    std::snprintf(buf, sizeof buf, "ours %.2f ms/frame:", total);
    std::string out = buf;
    for (int k = 0; k < settings::SELFPROF_TOP && k < (int)v.size(); ++k) {
        std::snprintf(buf, sizeof buf, " %s %.2f%s", NAMES[v[k].second], v[k].first, k + 1 < settings::SELFPROF_TOP ? "," : "");
        out += buf;
    }
    std::snprintf(buf, sizeof buf, "; longest at once: %s %.1f ms", NAMES[g_longest_slot], (double)g_longest / g_per_ms);
    g_longest = 0;
    out += buf;
    std::snprintf(buf, sizeof buf, " (the longest single jobs: %s %.1f ms", g_sub_name[0], (double)g_sub[0] / g_per_ms);
    out += buf;
    std::snprintf(buf, sizeof buf, ", %s %.1f ms)", g_sub_name[1], (double)g_sub[1] / g_per_ms);
    g_sub[0] = g_sub[1] = 0; g_sub_name[0] = g_sub_name[1] = "";
    return out + buf;
}

} // namespace sh2vr::selfprof
