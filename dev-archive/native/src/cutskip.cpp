// cutskip.cpp -- the cutscene skip: the picture darkens while the button is held, and once it is settled it goes through (SH2-092, b198).
// The rules and what the logs say are in skiphold.h; the darkness is set through cutfade.cpp; the button itself is handed to the game in
// buttons.cpp (on_input), which asks skip_press() and skip_keep_out(). sh2vr_noskipdim.txt = all of it off, the game's own skip.
// Until b197 this stood in cutscreen.cpp (b134 to b136).
#include "cutscreen.h"
#include "cutscreen_internal.h"

#include <atomic>
#include <string>
#include <vector>

#include "buttons.h"
#include "settings.h"
#include "skiphold.h"
#include "ue.h"

namespace sh2vr::cutscreen {

namespace {
SkipHold g_hold{settings::CUTSCENE_SKIP_DARK_S, settings::CUTSCENE_SKIP_COMMIT_AT, settings::CUTSCENE_SKIP_AGAIN_S, settings::CUTSCENE_SKIP_WAIT_MAX_S};
std::atomic<bool> g_press{false}, g_keep_out{false};   // read by the pad's thread
bool g_off = false, g_was_down = false;
float g_off_look = 1000.0f, g_bar_look = 1000.0f, g_bar_most = 0.0f;
int g_can = -1;                // the cutscene may be skipped: 1 / 0, -1 = could not ask
int g_said_skip = 0;
bool say() { return g_said_skip < 60 && ++g_said_skip > 0; }

// A yes/no field of the cutscene player, or of a struct in it. -1 = not there.
int flag(API::UObject* o, const wchar_t* in, const wchar_t* field) {
    if (!ue::alive(o)) return -1;
    auto* cls = o->get_class();
    auto* base = reinterpret_cast<uint8_t*>(o);
    API::UStruct* where = cls;
    if (cls != nullptr && in != nullptr) {
        auto* p = cls->find_property(in);
        if (p == nullptr || p->get_class() == nullptr || p->get_class()->get_name() != L"StructProperty") return -1;
        base += p->get_offset();
        where = reinterpret_cast<API::FStructProperty*>(p)->get_struct();
    }
    auto* f = where != nullptr ? where->find_property(field) : nullptr;
    if (f == nullptr || f->get_class() == nullptr || f->get_class()->get_name() != L"BoolProperty") return -1;
    return reinterpret_cast<API::FBoolProperty*>(f)->get_value_from_propbase(base + f->get_offset()) ? 1 : 0;
}

// The game's own ring, for the log only: its bar has a Percent of its own beside the widget's, which never moved (b134).
void read_bar(float delta) {
    static std::vector<API::UObject*> rings;
    g_bar_look += delta;
    if (g_bar_look >= 0.5f) {
        g_bar_look = 0.0f;
        rings.clear();
        if (auto* cls = ue::find_class(settings::CUTSCENE_SKIP_WIDGET_CLASS))
            for (auto* o : cls->get_objects_matching<API::UObject>(false))
                if (ue::alive(o) && ue::name_of(o).find("Default__") == std::string::npos && rings.size() < 8) rings.push_back(o);
    }
    for (auto* w : rings) {
        if (!ue::alive(w)) continue;
        auto** bar = ue::prop<API::UObject*>(w, L"Skip_ProgressBar");
        const float* v = bar != nullptr && ue::alive(*bar) ? ue::prop<float>(*bar, L"Percent") : nullptr;
        if (v != nullptr && *v > g_bar_most) g_bar_most = *v;
    }
}
} // namespace

bool skip_press() { return g_press.load(); }
bool skip_keep_out() { return g_keep_out.load(); }
float skip_dark() { return g_hold.dark; }

// The cutscene stopped, or is about to end by itself: hands off the button at once (it must not reach the game in play).
void skip_over(const char* how) {
    g_press.store(false); g_keep_out.store(false);
    if (g_hold.dark > 0.0f && say()) LOGI("%s cutskip: %s: the game had seen the button held for %.2f s, the picture %.2f dark%s; the game's own ring got to %.2f", TAG, how, g_hold.seen_s, g_hold.dark, g_hold.settled ? " and settled" : "", g_bar_most);
    g_hold.over();
    g_bar_most = 0.0f; g_was_down = false; g_can = -1;
}

void skip_dim(float delta) {
    g_off_look += delta;
    if (g_off_look >= 1.0f) { g_off_look = 0.0f; g_off = GetFileAttributesW((appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_noskipdim.txt").c_str()) != INVALID_FILE_ATTRIBUTES; }
    if (!settings::CUTSCENE_SKIP_DIM || g_off || !g_flat || g_fade != Fade::Idle) {
        if (g_press.load() || g_keep_out.load() || g_hold.dark > 0.0f) skip_over("no skip here any more");
        return;
    }
    const bool finger = buttons::skip_button_down();
    if (finger && !g_was_down) {
        cutscene_playing();   // finds the one that plays
        g_can = flag(g_playing_cp, L"SkipSettings", L"CanBeSkipped");
        if (say()) LOGI("%s cutskip: the button is down, %.2f s after the game last saw it let go%s; this cutscene can be skipped %d (-1 = not known), waits for the world to load %d, that is done %d", TAG, g_hold.since_up,
                        g_hold.since_up < settings::CUTSCENE_SKIP_AGAIN_S ? " (kept from the game until it counts one again)" : "", g_can, flag(g_playing_cp, L"SkipSettings", L"WaitForStreamingConditionsCompletion"), flag(g_playing_cp, nullptr, L"StreamingSkipConditionsMet"));
    }
    g_was_down = finger;
    const bool was_settled = g_hold.settled;
    const float was_dark = g_hold.dark;
    const SkipHold::Out o = g_hold.step(finger && g_can != 0, delta);   // one that cannot be skipped: no darkening, the button as it is
    g_press.store(o.press); g_keep_out.store(o.keep_out && g_can != 0);
    if (finger || g_hold.settled) read_bar(delta);
    if (g_hold.settled && !was_settled && say()) LOGI("%s cutskip: settled at %.2f dark: the skip goes through even if the button is let go now", TAG, g_hold.dark);
    if (o.gave_up || o.let_go) {
        camera_fade(was_dark, 0.0f, settings::CUTSCENE_SKIP_BACK_S, false);
        if (say()) LOGI("%s cutskip: %s at %.2f dark: the picture comes back (the game's own ring got to %.2f)", TAG, o.gave_up ? "GIVEN UP: the game did not skip" : "let go early", was_dark, g_bar_most);
        g_bar_most = 0.0f;
        return;
    }
    if (g_hold.dark > 0.0f) darken(g_hold.dark);
}

} // namespace sh2vr::cutscreen
