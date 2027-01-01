// cutfade.cpp -- the darkness of the cutscene screen, held at the last step before a view is drawn (SH2-092, b198, 2026-12-25).
//
// Tefa 2026-12-21, worn b137: "there is still flickering when ending the cutscene"; "it has to hold strong until the game is handed back
// to the player without any glitches in it".
// Which step runs last: our tick comes BEFORE the engine's; a cutscene's own fade track and the game's end handlers set the camera's fade
// inside the engine's tick, so theirs won for that frame. The view reads the fade when it is made, after all of that, and UEVR calls us at
// the start of that very step (on_pre_calculate_stereo_view_offset) [inferred-static 2026-12-25, the exe read: exe+4C52AD1 calls the view's
// projection, where UEVR's call comes from; exe+4C52B3E to 4C52B63 then reads the camera manager's fade: on or off, colour, amount]. So the wish of this frame is set in the tick AND put back there. The proof: each hold says in how many
// views the fade had been changed by someone else before we put it back.
//
// The timed fades are ours too now: the engine's own (StartCameraFade) stops at once when a fade track sets a fade by hand, which showed the full
// picture in the first frame of a fade-in ("the cutscene started with a flicker", Tefa, b135) [inferred, not measured].
#include "cutscreen.h"
#include "cutscreen_internal.h"

#include <cstring>

#include "faderamp.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::cutscreen {

namespace {
// Our black carries a mark no eye can see, so that a fade set by somebody else is told from ours, and so that the camera
// manager's fade colour, which has no name the engine tells, is found in it by looking for the mark.
constexpr ue::Color MARK{1.1e-5f, 2.3e-5f, 3.7e-5f, 1.0f};
struct Fades { ue::Color colour; float amount; };   // FadeColor, then FadeAmount (checked when it is found, not assumed)
static_assert(sizeof(ue::Color) == 16 && sizeof(Fades) == 20);

ue::Color g_colour = MARK;     // what we fade to
float g_wish = -1.0f;          // this frame's darkness, under 0 = none of ours
int g_black_n = 0;             // b216: fully dark frames running
float g_wish_before = -1.0f;   // and the frame's before it
FadeRamp g_ramp;
int g_at = 0;                  // where the fade colour stands in the camera manager; 0 not looked, -1 not found
int g_tries = 0, g_size = 0;
// [inferred-static 2026-12-25] SetManualCameraFade (exe+4E77430) writes the colour at 0x2DC, the amount at 0x2EC and the bits at 0x33F0 (4 = the
// fade is on). The first two are found again by the mark at run time; the bits are read only when the colour stands where it did in that exe.
constexpr int FADE_AT = 0x2DC, FADE_BITS_AT = 0x33F0;
constexpr uint32_t FADE_ON_BIT = 4;

// one hold, for its line in the log
int g_views = 0, g_changed = 0;
float g_lightest = 1.0f;
ue::Color g_theirs{};

// the game's own fade in this cutscene
bool g_game_have = false;
// b216: the light colour the game had set under our black at this cutscene's start (alpha 0 = none), and our way from the black into it
constexpr ue::Color NO_LIGHT{0.0f, 0.0f, 0.0f, 0.0f};   // spelled out: an empty ue::Color is WHITE (the first try of b216 found a white fade in every scene by it)
ue::Color g_light = NO_LIGHT;
float g_into_t = -1.0f, g_into_in_s = 0.0f;   // seconds on that way, under 0 = not on it; the fade in that follows
ue::Color g_game{};
float g_game_most = 0.0f;
bool g_flat_start = false;     // b216: a cutscene is beginning (its light colour is looked for); its end is not
int g_said_fade = 0;
bool say() { return g_said_fade < 60 && ++g_said_fade > 0; }

bool same(const ue::Color& a, const ue::Color& b) { return std::memcmp(&a, &b, sizeof a) == 0; }
float light(const ue::Color& c) { return 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b; }

API::UObject* camera_manager() {
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    return cm != nullptr && ue::alive(*cm) ? *cm : nullptr;
}

// Called right after our marked black was set: the one place in the object that holds the mark and, behind it, our amount.
void find(API::UObject* cm, float amount) {
    if (g_at != 0 || g_tries >= 5) return;
    ++g_tries;
    auto* cls = cm->get_class();
    const int size = cls != nullptr ? cls->get_properties_size() : 0;
    int hits = 0, at = 0;
    if (size > 0x100 && size < 0x20000) {
        const auto* b = reinterpret_cast<const uint8_t*>(cm);
        for (int o = 0x28; o + (int)sizeof(Fades) <= size; o += 4) {
            Fades f;
            std::memcpy(&f, b + o, sizeof f);
            if (same(f.colour, MARK) && f.amount == amount) { ++hits; at = o; }
        }
    }
    if (hits == 1) { g_at = at; g_size = size; LOGI("%s cutfade: the camera's fade stands at 0x%X of its manager (%d bytes long)", TAG, at, size); }
    else if (g_tries >= 5) { g_at = -1; LOGW("%s cutfade: the camera's fade was not found in its manager (%d place(s) with the mark, %d bytes): it is set all the same, but who else sets it is not told", TAG, hits, size); }
}
bool read(API::UObject* cm, Fades& f) {
    if (g_at <= 0) return false;
    std::memcpy(&f, reinterpret_cast<const uint8_t*>(cm) + g_at, sizeof f);
    return true;
}
bool switched_on(API::UObject* cm) {
    if (g_at != FADE_AT || g_size < FADE_BITS_AT + 4) return true;   // not known: as before, taken for on
    uint32_t bits = 0;
    std::memcpy(&bits, reinterpret_cast<const uint8_t*>(cm) + FADE_BITS_AT, sizeof bits);
    return (bits & FADE_ON_BIT) != 0;
}
bool set(API::UObject* cm, float amount) {
    // SetManualCameraFade(FadeAmount, Color, bFadeAudio): set now, no animation, held until the next StartCameraFade.
    // b122: it writes the amount the view reads each frame, so it also works with the world paused (the engine's own
    // timed fade is moved on by the camera update, which a paused world skips [inferred, UE 5.1 source])
    return ue::call(cm, L"SetManualCameraFade", {ue::Arg(amount), ue::Arg(g_colour), ue::Arg(false)});
}
bool apply(float amount) {
    API::UObject* cm = camera_manager();
    if (cm == nullptr || !set(cm, amount)) return false;
    g_wish = amount;
    if (g_at == 0 && amount > 0.0f && same(g_colour, MARK)) find(cm, amount);
    return true;
}
} // namespace

bool manual_fade(float amount) {
    if (g_into_t >= 0.0f) { g_into_t = -1.0f; g_colour = MARK; }   // b216: a new black on the way into the light: black
    g_ramp.stop();
    return apply(amount);
}
bool manual_black() { return manual_fade(1.0f); }
int black_frames() { return g_black_n; }
bool fade_running() { return g_ramp.on || g_into_t >= 0.0f; }
bool darken(float amount) { const float r = g_ramp.value(); return apply(r > amount ? r : amount); }   // a fade under way goes on: the darker of the two

// SH2-235 (wallfade.cpp): a darkness that gives way to every other. Asked LAST in the frame, after the load's, the
// death's and the cutscene's own: where one of those asked for a darkness in this frame the darker of the two is shown;
// where the fade standing in the camera is the game's own (a fade track, another colour than ours) it is left alone.
bool shade(float amount) {
    API::UObject* cm = camera_manager();
    if (cm == nullptr) return false;
    Fades f{};
    if (g_wish < 0.0f && read(cm, f) && switched_on(cm) && !same(f.colour, g_colour) && f.amount > 0.004f) return false;
    return apply(g_wish > amount ? g_wish : amount);
}
// The shade is over: the fade is switched off, unless somebody asked for one in this frame or the game has set its own.
void shade_end() {
    if (g_wish >= 0.0f) return;
    API::UObject* cm = camera_manager();
    Fades f{};
    if (cm != nullptr && (!read(cm, f) || same(f.colour, g_colour)))
        ue::call(cm, L"StartCameraFade", {ue::Arg(0.0f), ue::Arg(0.0f), ue::Arg(0.01f), ue::Arg(g_colour), ue::Arg(false), ue::Arg(false)});
}

bool camera_fade(float from, float to, float seconds, bool hold) {
    if (g_into_t >= 0.0f) { g_into_t = -1.0f; g_colour = MARK; }
    if (!apply(from)) return false;
    g_ramp.start(from, to, seconds, hold);
    return true;
}

bool start_fade_in(float seconds) {
    if (g_light.a <= 0.0f) return camera_fade(1.0f, 0.0f, seconds, false);
    if (!apply(1.0f)) return false;
    g_ramp.stop();
    g_into_t = 0.0f; g_into_in_s = seconds;
    if (say()) LOGI("%s cutfade: the start: the game fades in from %.2f %.2f %.2f here: our black goes into that first (%.1f s), then the picture comes in from it", TAG, g_light.r, g_light.g, g_light.b, settings::CUTSCENE_START_TO_LIGHT_S);
    return true;
}

// First thing in the frame, before anyone asks for a darkness.
void frame_begin(float delta) {
    g_wish_before = g_wish;
    g_black_n = g_wish > 0.996f ? g_black_n + 1 : 0;
    g_wish = -1.0f;
    if (g_into_t >= 0.0f) {   // b216: still fully covered, the cover's colour goes from black to the game's own
        g_into_t += delta;
        const float k = into_light(g_into_t, settings::CUTSCENE_START_TO_LIGHT_S);
        g_colour = ue::Color{g_light.r * k, g_light.g * k, g_light.b * k, 1.0f};
        apply(1.0f);
        if (k < 1.0f) return;
        g_into_t = -1.0f;
        g_ramp.start(1.0f, 0.0f, g_into_in_s, false);
        return;
    }
    if (!g_ramp.on) return;
    if (!g_ramp.step(delta)) { apply(g_ramp.value()); return; }
    // done, and nothing is held: the fade is switched off, unless the game has set its own meanwhile
    API::UObject* cm = camera_manager();
    Fades f{};
    // (b216: one of the same colour but darker than our last is the game's own, still fading in: it goes on alone)
    if (cm != nullptr && (!read(cm, f) || (same(f.colour, g_colour) && !(g_light.a > 0.0f && f.amount > g_wish_before + 0.004f))))
        ue::call(cm, L"StartCameraFade", {ue::Arg(0.0f), ue::Arg(0.0f), ue::Arg(0.01f), ue::Arg(g_colour), ue::Arg(false), ue::Arg(false)});
    g_colour = MARK;
}

// The last step before this view is drawn.
void fade_at_view() {
    if (g_wish < 0.0f) return;
    API::UObject* cm = camera_manager();
    if (cm == nullptr) return;
    Fades f{};
    if (!read(cm, f)) { set(cm, g_wish); return; }
    const bool on = switched_on(cm);
    // b216: fading in from the game's own colour, one of that colour and darker than ours is the game's fade, not ours: it wins
    const bool ours = same(f.colour, g_colour) && !(g_light.a > 0.0f && g_ramp.on && f.amount > g_wish + 0.004f);
    if (!ours && on && g_flat_start && g_wish > 0.996f && f.amount > 0.05f && light(f.colour) > settings::CUTSCENE_START_LIGHT_FROM && g_light.a <= 0.0f) { g_light = f.colour; g_light.a = 1.0f; }
    const AtView what = at_view(g_wish, f.amount, ours, on);
    if (g_wish > 0.996f) {
        ++g_views;
        if (what == AtView::PUT_BACK) { ++g_changed; if (!on) g_lightest = 0.0f; else if (f.amount < g_lightest) g_lightest = f.amount; if (!ours) g_theirs = f.colour; }
    }
    if (what == AtView::PUT_BACK) set(cm, g_wish);
}

void hold_report(const char* which) {
    const char* shade = same(g_colour, MARK) ? "black" : "the light colour";
    if (g_views > 0 && say()) {
        if (g_at <= 0) LOGI("%s cutfade: %s: %s in %d view(s); whether anyone else set the fade meanwhile cannot be read", TAG, which, shade, g_views);
        else if (g_changed == 0) LOGI("%s cutfade: %s: %s in %d view(s), nobody touched it", TAG, which, shade, g_views);
        else LOGI("%s cutfade: %s: %s in %d view(s); in %d of them the game had changed it and it was put back before the view was drawn (the lightest: %.2f, colour %.2f %.2f %.2f)", TAG, which, shade, g_views, g_changed, g_lightest, g_theirs.r, g_theirs.g, g_theirs.b);
    }
    g_views = g_changed = 0; g_lightest = 1.0f; g_theirs = {};
}

// While the cutscene plays with no fade of ours: what fade does it set itself? A fade track writes its colour from its first frame on.
void note_game_fade() {
    if (g_wish >= 0.0f) return;
    API::UObject* cm = camera_manager();
    Fades f{};
    if (cm == nullptr || !read(cm, f) || same(f.colour, MARK)) return;
    if (!g_game_have) {
        g_game_have = true; g_game = f.colour;
        if (say()) LOGI("%s cutfade: this cutscene fades by itself to the colour %.2f %.2f %.2f (now %.2f)", TAG, f.colour.r, f.colour.g, f.colour.b, f.amount);
    }
    if (f.amount > g_game_most) { g_game_most = f.amount; g_game = f.colour; }
}
void new_cutscene() { g_light = NO_LIGHT; g_into_t = -1.0f; g_flat_start = true; g_colour = MARK; g_game_have = false; g_game_most = 0.0f; g_views = g_changed = 0; g_lightest = 1.0f; }

// Tefa 2026-12-21: "finish with a fade to black, oh or fade to white maybe, both other cutscenes were outside where the games own cutscenes
// fade in and out going white not black to complement the fog!"; 2026-12-25: "game's own light". So since b199 a cutscene whose own fade is light
// ends in that colour (faderamp.h light_end). What it costs: black hides a frame the injector drops at the switch, a light colour shows it.
void end_colour() {
    g_colour = MARK;
    g_light = NO_LIGHT; g_into_t = -1.0f; g_flat_start = false;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::CUTSCENE_BLACK_FILE;
    const bool black_asked = GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
    const bool game_light = g_game_have && light(g_game) > settings::CUTSCENE_WHITE_FROM;
    const bool dark_already = g_wish > 0.0f || g_wish_before > 0.0f;   // the skip's dimming, this frame or the one before (its stop comes between two)
    const bool to_light = settings::CUTSCENE_END_LIGHT && light_end(black_asked, game_light, dark_already);
    if (to_light) { g_colour = g_game; g_colour.a = 1.0f; }
    if (say()) LOGI("%s cutfade: the end in %s (the game's own fade here: %s%s)", TAG, to_light ? "the game's own light colour" : "black", !g_game_have ? "none seen" : game_light ? "a light one" : "a dark one",
                    !game_light || to_light ? "" : !settings::CUTSCENE_END_LIGHT ? "; ours is always black" : black_asked ? "; sh2vr_cutblack.txt asks for black" : "; the picture was already dimmed: a skip");
}

} // namespace sh2vr::cutscreen
