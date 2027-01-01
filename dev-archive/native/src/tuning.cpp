// tuning.cpp -- see tuning.h.
#include "tuning.h"

#include <unordered_map>

#include <algorithm>
#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cwchar>
#include <string>

#include "common.h"
#include "settings.h"
#include "uevr/API.hpp"

namespace sh2vr::tuning {

namespace {
struct Row { const wchar_t* name; float value; };
// the set Tefa could not tell from the game's own values (modding-notes/2026-11-13c, section 6, set C)
constexpr Row ROWS[] = {
    {L"r.Lumen.Reflections.DownsampleFactor", 2.0f},                          // game: 1
    {L"r.Lumen.Reflections.ScreenSpaceReconstruction.NumSamples", 3.0f},      // game: 5
    {L"r.Lumen.Reflections.MaxRoughnessToTrace", 0.25f},                      // game: 0.4; 2026-12-21 Tefa on 0.25 (the road less mirror-like than the game's): "good"
    // 2026-11-22 (b039): r.AOGlobalDistanceField 0 is OUT of this set. Outdoors it removes the town's dense fog and leaves
    // the road too bright (Tefa on b038: "missing a layer of lighting ... fog is missing a layer that makes it dense");
    // the 2026-11-13 judgement was made indoors. Pictures: modding-notes/2026-11-22b. The game's own 1 stays.
    {L"r.DistanceFieldAO", 0.0f},                                             // game: 1
    {L"r.Lumen.ScreenProbeGather.DownsampleFactor", 32.0f},                   // game: 16
    // b210 (2026-12-29, row SH2-159, F-701, the pulsing cupboard glass): the far-light store traces no OLD entry again (game:
    // up to 300 a frame). Every new trace of the same entry came out different and glass shows one entry nearly raw, so the
    // panes jumped 4 to 25 % from frame to frame; with 0: 0.3 to 1 %. New entries are still traced. Tefa, worn 2026-12-28/29:
    // the pulse "stopped", new rooms and the street as normal, flashlight: "can't see anything wrong". Not cured by it: each
    // eye has a store of its own, so the shine on glass can differ between the eyes (SH2-091; note 2026-12-28c section 8).
    {L"r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget", 0.0f},
    // b219 (2026-12-30, row SH2-082, THE SHIMMER): how many frames the bounce light remembers. In a dark room with a small, very bright
    // opening (garage gap, boarded windows) the light round it faded over some 24 frames and jumped back in one, up to 9 %. Patches that
    // wander by more than 1 %: 5.2 % of the picture at 10, 2.1 at 32, 0.8 at 64 (note 2026-12-30, section 11). Tefa at the monitor, not
    // told which was which: "3 was best" = 64. The flashlight's light follows as fast as before, no frame time.
    {L"r.Lumen.ScreenProbeGather.Temporal.MaxFramesAccumulated", 64.0f},      // game: 10
    // b220 (2026-12-31, SH2-082): the price of the 64: wall that has just come into view starts with a wrong, too bright first light, and the
    // long memory held on to it (Tefa on b219: "light and shadows possibly too get stuck on walls and then gradually dissapear", boxy
    // patches after a door). A stricter rule for which old light may be used again: patches still off after 24 pictures 20-26 % -> 0-4 %, the
    // garage gap as calm as before (0.7 %). 0.001 is too strict: the shimmer is back (3.6 %). Note 2026-12-30, section 15.
    {L"r.Lumen.ScreenProbeGather.Temporal.DistanceThreshold", 0.0015f},       // game: 0.005
    // b221 (2026-12-31, SH2-082, SH2-091): THE TWO EYES GOT DIFFERENT BOUNCE LIGHT. The bounce light first looks for light in the eye's own
    // picture (its screen traces) and only then in the store of the room. At the edge of a picture there is nothing more to look up, so a wall
    // was up to 59 % darker in the eye whose edge it stood at (Tefa: "that eye difference in shade"). Looking only in the store: both eyes agree
    // (over 10 %: 9.2 -> 0.1 % of the shared picture). The store alone is coarse and darker near walls, so each object's fine shape is traced
    // again; for the bounce light only, the reflections stay on the coarse one as they were. No dearer on the card. Note 2026-12-30, section 17.
    {L"r.Lumen.ScreenProbeGather.ScreenTraces", 0.0f},                        // game: 1
    {L"r.Lumen.TraceMeshSDFs.Allow", 1.0f},                                   // game: 0 at this quality
    {L"r.Lumen.Reflections.TraceMeshSDFs", 0.0f},                             // game: 1, but without effect while the line above was 0
    // 2026-11-22 (Tefa: "ray tracing off for good yes, we build it around rt off"): the game puts these back to 1 from its
    // own Raytracing setting (the file rewrote itself to On at exit), so they sit here, where they are looked at again
    {L"r.Lumen.HardwareRayTracing", 0.0f},                                    // game: 1 (ray-traced light)
    {L"r.Lumen.Reflections.HardwareRayTracing", 0.0f},                        // game: 1 (ray-traced reflections)
    // 2026-12-05 (row SH2-035, Tefa after wearing b059: "you said you can make the reflections all the same dark one that
    // doesn't have all the detail on them, i would like that please"): no reflection taken from each eye's own picture,
    // so both eyes show the same, duller puddle and it no longer changes with the head's tilt. Cost: none measured
    // (dev-archive/recon/2026-12-03c-no-warp-72/sweep_yard.tsv: -0.04 ms of 15.15, the picture inside its noise).
    // Was only in this PC's sh2vr_devcvars.txt (since 2026-12-05 02:5x); now in every build.
    {L"r.Lumen.Reflections.ScreenTraces", 0.0f},                              // game: 1
    // 2026-12-18 (row SH2-045, Tefa worn on b097: "yes, simple reflections now and keep hunting the real fault"): the
    // Lumen reflections off; the engine's screen reflections take over. With an inner picture below 100 % the right
    // eye's Lumen reflections carry a second picture over the whole eye and a coloured mess left of the column where
    // the left eye's FULL-size picture would end (modding-notes/2026-12-18d). Off: both gone, power lines show in the
    // puddles, reflections fade when what they mirror leaves the view. Comes out again when the fault is cured.
    // b119 (2026-12-19, rows SH2-045 / SH2-065): the fault is cured (the wipe, always on since b115; Tefa worn on b118:
    // "5 clean, this is amazing") and Tefa chose the full reflections: "1 the blocky ones and figure out power lines".
    // So the Lumen reflections are ON again by default; sh2vr_simplerefl.txt in the profile = the simple ones (to compare).
    {L"r.Lumen.Reflections.Allow", 1.0f},                                     // game: 1
    // THE RIGHT EYE'S COLOUR MESS (SH2-045, found 2026-12-18 with eyeshot on the real headset): for the first minutes
    // after the game starts, with a menu screen up, the right eye's reflections showed another picture's leftovers. The
    // engine lets pictures that live for one frame share the same graphics memory; switched off, each has its own and
    // the mess is gone (off -> clean, on -> mess, 3 switches in a row while it showed). Engine: 1.
    // b108: NOT set any more. b107 set r.RDG.TransientAllocator 0 here: the colour junk went, but a faint zoomed second
    // picture stayed (the wrong read is still made, it just reads a sane picture), and 2 of 6 starts crashed about 40 s
    // into play at the same address (0 of about 10 starts before it). Kept as a finding, not as a setting.
};
// 2026-12-10 (b079, rows SH2-048 / SH2-049; Tefa: "please do these"): LESS TO DRAW. At the prison armory the frame is
// limited by the processor's RHI thread, not the card (modding-notes/2026-12-10c), so what pays there is fewer drawing
// commands. Level 1: fixed lamps no longer redraw, every frame, the shadows of things that move (about 1.0 ms of 13.5,
// n=3); the still world's stored shadows stay, but hands, gun, enemies and doors cast none from fixed lamps. Level 2
// adds three small ones (1.25 ms together, n=2). Unlike ROWS these are put BACK to the game's values when the level
// drops, so the switch file sh2vr_lessdraw.txt (one number, read at every check) flips them live for Tefa's eyes.
struct DrawRow { const wchar_t* name; float less; float game; int level; };
constexpr DrawRow DRAW_ROWS[] = {
    // 2026-12-18 (Tefa: "i think the game has to have those shadows, but, this is one setting that we need for the launcher
    // to be ticked on or off for weaker pc's"): moved from level 1 to level 2, with r.Shadow.PerObject. The build's own level is
    // now 1 = only the savings nobody can see; level 2 is the weaker-PC setting (SH2-070), to become a launcher tick box.
    {L"r.Shadow.CachedShadowsCastFromMovablePrimitives", 0.0f, 1.0f, 2},
    // b084 (2026-12-10 evening): the engine draws every decal that is large on screen TWICE (a mask step, then the decal),
    // only to save the card some shading. At the armory that is 756 of 4360 draws and 1420 of 2614 pipeline changes a
    // frame (cmdcount.cpp), on the thread that is the limit. Off: the picture of the room is the same pixel for pixel
    // (recon/2026-12-10f-rhi-thread-profile/armory-stencil-diff-x8.png); the card shades a little more.
    {L"r.Decal.StencilSizeThreshold", -1.0f, 0.1f, 1},
    // b087 (2026-12-11): moved from level 2 to level 3, so the build's own level (2) leaves it at the game's value.
    // Tefa, worn on b086: "the shadows ... when i run, they do pop in front of me, sometimes when i walk too, like things
    // load in too late". This row makes small things start casting shadows only when they are nearer: the prime suspect.
    {L"r.Shadow.RadiusThreshold", 0.1f, 0.04f, 3},        // small things stop casting shadows a little sooner
    {L"r.Shadow.PerObject", 0.0f, 1.0f, 2},               // no extra per-object shadow pass
    {L"r.Nanite.MaterialVisibility", 1.0f, 0.0f, 1},      // materials that are off screen are skipped
};
int g_draw_level = -1;   // the level last applied (-1: nothing yet)

// 2027-01-01 (SH2-227, F-802): A SETTING IS LOOKED UP BY NAME ONCE. The check looked every row up by its name each
// time: 6 to 7 ms in one go every 5 s [measured 2027-01-01, b246, the cost line's "longest single jobs: tuning 6.6 ms"].
// A setting's object stays where it is for the whole run, so it is kept; one not found yet is asked for again at most
// every TUNING_FIND_AGAIN_S (the game registers some late).
struct Kept { API::IConsoleVariable* v = nullptr; float again = 0.0f; };
std::unordered_map<const wchar_t*, Kept> g_kept;   // by the name's own address: every name here is a fixed text
float g_kept_clock = 0.0f;
API::IConsoleVariable* find_kept(API::FConsoleManager* cm, const wchar_t* name) {
    Kept& k = g_kept[name];
    if (k.v != nullptr) return k.v;
    if (g_kept_clock < k.again) return nullptr;
    k.v = cm->find_variable(name);   // the one real look-up
    k.again = g_kept_clock + settings::TUNING_FIND_AGAIN_S;
    return k.v;
}

int draw_level() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_lessdraw.txt";
    FILE* f = nullptr; int m = settings::LESSDRAW_LEVEL;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        int a = 0; if (fscanf_s(f, "%d", &a) == 1 && a >= 0 && a <= 3) m = a;
        fclose(f);
    }
    return m;
}

// sets each row to its cheaper value at or below the level and to the game's value above it; logs only a change
void apply_draw_rows(API::FConsoleManager* cm) {
    const int level = draw_level();
    int put = 0;
    for (const DrawRow& r : DRAW_ROWS) {
        auto* v = find_kept(cm, r.name);
        if (v == nullptr) continue;
        const float want = r.level <= level ? r.less : r.game;
        if (std::fabs(v->get_float() - want) < 0.001f) continue;
        v->set(want);
        ++put;
    }
    if (level != g_draw_level || put > 0)
        LOGI("%s tuning: less to draw, level %d (0 the game's own, 1 the savings nobody sees (no decal mask step, off-screen materials skipped), 2 the weaker-PC setting: + no moving-thing shadows from fixed lamps and no per-object shadow pass, 3 + small things' shadows start nearer), %d value(s) put", TAG, level, put);
    g_draw_level = level;
}

float g_since = 0.0f;
int g_said = 0;
// 2026-11-13: a value the engine does not keep (MaxRoughnessToTrace read back unchanged every time) was re-set every 5 s
// all run, the suspect for Tefa's freeze every 4-5 s. Now each value gets TUNING_MAX_TRIES tries in a row, then is left.
int g_tries[sizeof(ROWS) / sizeof(ROWS[0])] = {};   // one counter per row (2026-11-22: was a bare 6)
bool g_off_said = false;

// b100 (2026-12-18, rows SH2-045 / SH2-065): sh2vr_lumenrefl.txt in the profile = the Lumen reflections stay ON for
// this run. b119: ON is the build's own now; the file switch is turned round: sh2vr_simplerefl.txt = the simple
// reflections for this run (the Allow row then asks for 0). Looked for at every check, so it flips live. A
// sh2vr_lumenrefl.txt left in a profile does nothing any more.
bool simple_reflections_wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_simplerefl.txt";
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}
bool g_lumen_said = false;

// ⚠ b110: NOT A CURE, SWITCHED OFF IN THE BUILD (settings::BENTNORMAL_OFF false). b109's second start showed the faint
// second picture at 7 of 7 pauses with this step at 0: switching it only moves which leftovers the unfilled read picks
// up (modding-notes/2026-12-19b). Kept as a test lever; what follows is what b109 believed.
// b109 (2026-12-19, row SH2-045): THE RIGHT EYE'S COLOUR MESS / DOUBLE PICTURE, NAMED. With the world paused (the
// engine's own pause is enough, no menu needed) the right eye's "bent normal" picture (the bounce light's close-range
// shadowing, r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal, made new every frame) is read without having been
// filled: what shows is whatever lay in that graphics memory before, as shading: other pictures' colours, or, with
// each picture in its own memory, the left eye's finished full-size picture read pixel for pixel. Off = clean,
// on = mess, 5 switches in a row with the game paused, both ways of sharing memory [verified-live 2026-12-19, real
// headset, eyeshot]. In play the step changes the picture by 0.1 to 0.2 of 255 in each eye, inside the noise.
// WHY the paused right eye's picture is not filled is NOT known (the step is the stock engine's and has no pause
// branch; a pause removes all see-through drawing, 22 pieces a frame, which moves every one-frame picture's memory).
// So the step is off from the first frame, main menu included (ROWS wait for the player's character), looked at
// every BENTNORMAL_CHECK_S because the game writes its own values back at loads.
// sh2vr_bentnormal.txt in the profile = the game's own 1 (to compare, and to bring the mess back for a test).
float g_bent_since = 1000.0f;
int g_bent_said = 0;
void apply_bent_normal(float delta) {
    if (!settings::BENTNORMAL_OFF) return;
    g_bent_since += delta;
    if (g_bent_since < settings::BENTNORMAL_CHECK_S) return;
    g_bent_since = 0.0f;
    auto* cm = API::get()->get_console_manager();
    if (cm == nullptr) return;
    auto* v = find_kept(cm, L"r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal");
    if (v == nullptr) return;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_bentnormal.txt";
    const float want = GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES ? 1.0f : 0.0f;
    const float before = v->get_float();
    if (std::fabs(before - want) < 0.001f) return;
    v->set(want);
    if (g_bent_said < settings::BENTNORMAL_MAX_SAID) { ++g_bent_said; LOGI("%s tuning: the bent-normal step %g -> %g (%s)", TAG, before, v->get_float(), want == 0.0f ? "off: the paused right eye stays clean" : "sh2vr_bentnormal.txt says the game's own"); }
}

// b153 (2026-12-22, row SH2-091): THE ONE-EYE GHOST ON GLASS. A see-through surface takes its mirror light from a store of
// its own (Lumen's radiance cache for translucency); each eye holds its own copy, and the two copies show the same glass
// with a dark beam in different places (flower shop glass, real headset: the eyes' gap on the glass 3.0-3.4 of 255, and
// 1.1 with this off, n=2 runs; a full refresh of either light store, a finer or fuller store and the see-through grid's
// own switches did not move it: modding-notes/2026-12-22b). Off, glass takes that light the plain way: the same in both
// eyes, the dirt and the haze stay, the pane a little lighter (65 -> 74). OFF BY DEFAULT: sh2vr_glassfix.txt in the
// profile = on, looked at with the rows, live; the file away = the game's own 1 put back (only if we changed it).
// Which step runs last: the game writes its own values at loads; this is looked at again every check, as the rows are.
bool g_glass_ours = false;
void apply_glass_fix(API::FConsoleManager* cm) {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_glassfix.txt";
    const bool on = GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
    if (!on && !g_glass_ours) return;
    auto* v = find_kept(cm, L"r.Lumen.TranslucencyReflections.RadianceCache");
    if (v == nullptr) return;
    const float want = on ? 0.0f : 1.0f, before = v->get_float();
    if (on != g_glass_ours) LOGI("%s tuning: the glass fix %s (sh2vr_glassfix.txt %s): glass's mirror light %s", TAG, on ? "ON" : "off again", on ? "is in the profile" : "is gone", on ? "no longer read from each eye's own store" : "as the game has it");
    g_glass_ours = on;
    if (std::fabs(before - want) >= 0.001f) { v->set(want); LOGI("%s tuning: r.Lumen.TranslucencyReflections.RadianceCache %g -> %g", TAG, before, v->get_float()); }
}

bool kept_off() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_notune.txt";
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}
} // namespace

void tick(float delta) {
    g_kept_clock += delta;
    apply_bent_normal(delta);   // before everything else: it must hold at the main menu too
    if (!settings::TUNING_ON) return;
    g_since += delta;
    if (g_since < settings::TUNING_CHECK_S) return;
    g_since = 0.0f;
    if (API::get()->get_local_pawn(0) == nullptr) return;
    if (kept_off()) {
        if (!g_off_said) { g_off_said = true; LOGI("%s tuning: sh2vr_notune.txt is in the profile, the game's own values stay", TAG); }
        return;
    }
    auto* cm = API::get()->get_console_manager();
    if (cm == nullptr) return;
    apply_draw_rows(cm);
    apply_glass_fix(cm);
    int put = 0;
    for (size_t k = 0; k < sizeof(ROWS) / sizeof(ROWS[0]); ++k) {
        const Row& r = ROWS[k];
        if (g_tries[k] >= settings::TUNING_MAX_TRIES) continue;   // given up on: never set again this run
        auto* v = find_kept(cm, r.name);
        if (v == nullptr) continue;
        const bool simple = wcscmp(r.name, L"r.Lumen.Reflections.Allow") == 0 && simple_reflections_wanted();
        const float want = simple ? 0.0f : r.value;
        if (simple != g_lumen_said && wcscmp(r.name, L"r.Lumen.Reflections.Allow") == 0) {
            g_lumen_said = simple; g_tries[k] = 0;
            LOGI("%s tuning: %s", TAG, simple ? "sh2vr_simplerefl.txt is in the profile: the simple reflections for this run" : "sh2vr_simplerefl.txt is gone: the full Lumen reflections again");
        }
        const float before = v->get_float();
        const float close = want == 0.0f ? 0.001f : (std::min)(0.001f, 0.1f * std::fabs(want));   // b220: a wanted 0.0015 is not "there" at 0.002
        if (std::fabs(before - want) < close) { g_tries[k] = 0; continue; }
        v->set(want);
        ++put;
        if (std::fabs(v->get_float() - want) >= close && ++g_tries[k] >= settings::TUNING_MAX_TRIES) {
            // 2026-12-21: some values (MaxRoughnessToTrace) ignore a plain set but take a console command: one last try
            wchar_t cmd[160];
            swprintf_s(cmd, L"%ls %g", r.name, want);
            API::get()->execute_command(cmd);
            LOGI("%s tuning: %ls does not take a plain set (%g after setting %g); as a console command it reads %g; left alone from now on", TAG, r.name, before, want, v->get_float());
        }
        if (g_said < 30) { ++g_said; LOGI("%s tuning: %ls %g -> %g", TAG, r.name, before, v->get_float()); }
    }
    if (put > 0 && g_said < 30) LOGI("%s tuning: %d value(s) put (the game had its own back)", TAG, put);
}

} // namespace sh2vr::tuning
