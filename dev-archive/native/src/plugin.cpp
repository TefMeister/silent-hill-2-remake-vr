// plugin.cpp -- sh2vr: Silent Hill 2 (2024) VR, the C++ plugin the Lua pack is ported into (started 2026-10-23).
//
// The plugin runs beside jbusfield's Lua pack and praydog's sh2r.dll and takes modules over one at a time
// (modding-notes/2026-10-23-cpp-rewrite-plan.md). A module taken over is listed in tools/build.sh PORTED; the deploy
// writes scripts/sh2vr_ported.lua, and the Lua module stands down when it sees its name there.
// This file only wires things together; every feature lives in its own file.
//
// Ported so far:
//   animation.cpp  animation.lua: bone transforms on a PoseableMeshComponent (a library)
//   hands.cpp      hands.lua: the forearm hands (Hands Type 2), made from hands_parameters.json, hung on the controllers
//   ik.cpp         ik.lua: the IK arms (Hands Type 3, the one in use): a poseable body copy with a two-bone solver per arm
//   fingers.cpp    hands_animation.lua + the pose half of animation.lua: finger poses on both kinds of hands
//   fire.cpp       new: the right trigger fires a lowered gun through the weapon's own fire (door B)
//   rack.cpp       new: the pistol slide by hand, the RE8 recipe (LG puts the hand on, LT makes it rackable)
//   reload.cpp     new: the pistol magazine by hand (right B out, the hip ammo spot, back into the seat)
//   ghosthand.cpp  new: the Ghost Hand BeG0nE recorder of those gestures
//   input.cpp      the pad as the plugin last saw it, for the reload modules
//   ammo.cpp       new: the rounds in the gun, read and checked at every shot (manual-reload port, step 1)
//   crosshair.cpp  new: the game's HUD crosshair hidden for good (Tefa 2026-10-24: not used in the game at all)
//   camshake.cpp   new: no camera shake in VR (the pack's shake hooks sit in main.lua's dead section, SH2-067)
//   doorpush.cpp   new: push doors open with the hand, the leaf the hand is on (SH2-085; the pack's idea, never ran here)
//   padhold.cpp    new: the pad slot held connected in VR, the 'controller disconnected' box dismissed (SH2-062)
// Shared doors: ue.cpp (the game's functions by name), params.cpp (the pack's saved parameter files).
#include <windows.h>

#include <memory>

#include "bridge.h"
#include "camshake.h"
#include "buttons.h"
#include "deathview.h"
#include "common.h"
#include "crosshair.h"
#include "fadepanel.h"
#include "fingers.h"
#include "fire.h"
#include "frontgrip.h"
#include "ghosthand.h"
#include "holsters.h"
#include "ammocounter.h"
#include "twohand.h"
#include "rhbolt.h"
#include "cornermask.h"
#include "wiretest.h"
#include "wirestandin.h"
#include "wirepaint.h"
#include "arms.h"
#include "devturn.h"
#include "devcvars.h"
#include "doorpush.h"
#include "evplink.h"
#include "flyhold.h"
#include "gamevalues.h"
#include "drawnpose.h"
#include "warp.h"
#include "ghostfix.h"
#include "warpscale.h"
#include "deband.h"
#include "tuning.h"
#include "torch.h"
#include "shadowlamps.h"
#include "rdgworkers.h"
#include "farstore.h"
#include "gputimer.h"
#include "placelog.h"
#include "steadylight.h"
#include "reflprobe.h"
#include "rdglist.h"
#include "stripfill.h"
#include "reflwipe.h"
#include "bouncewipe.h"
#include "cmdcount.h"
#include "hitchlog.h"
#include "loadblack.h"
#include "moveweapon.h"
#include "endwalk.h"
#include "modeguard.h"
#include "modewatch.h"
#include "tickguard.h"
#include "volumeguard.h"
#include "decalhide.h"
#include "bounce.h"
#include "miststripes.h"
#include "lightfresh.h"
#include "lightshare.h"
#include "farshare.h"
#include "dlssprobe.h"
#include "roomscale.h"
#include "headwalk.h"
#include "viewease.h"
#include "wallfade.h"
#include "rumblelog.h"
#include "cutscreen.h"
#include "firstperson.h"
#include "traversalview.h"
#include "grabsoff.h"
#include "meleesound.h"
#include "newgun.h"
#include "places.h"
#include "places_wake.h"
#include "realcam.h"
#include "hurtfx.h"
#include "screenfx.h"
#include "shadows.h"
#include "selfprof.h"
#include "input.h"
#include "rack.h"
#include "ammo.h"
#include "behind.h"
#include "reload.h"
#include "revolver.h"
#include "sawnoff.h"
#include "tommy.h"
#include "hands.h"
#include "ik.h"
#include "smooth.h"
#include "padhold.h"
#include "params.h"
#include "settings.h"
#include "startsafe.h"
#include "stuckreload.h"
#include "uevr/Plugin.hpp"

using namespace sh2vr;

namespace {
class SH2Plugin : public uevr::Plugin {
public:
    void on_present() override { deband::on_present(); cmdcount::on_present(); gputimer::on_present(); wirepaint::on_present(); hitchlog::on_present(); }   // b053: the fog's lines pass without the frame warp

    void on_initialize() override {
        LOGI("%s loaded: hands + IK arms + finger poses + no crosshair, API %d.%d.%d", TAG, UEVR_PLUGIN_VERSION_MAJOR, UEVR_PLUGIN_VERSION_MINOR, UEVR_PLUGIN_VERSION_PATCH);
        params::load_all();
        startsafe::log_what_was_done();   // 2026-11-25 (SH2-032): config.txt was put back to safe values while this DLL loaded
        evplink::start(); flyhold::start(); gamevalues::start();   // 2026-12-22 (SH2-105): Enhanced VR Presence's game half: the link files and the MCP Game Bridge
    }

    void on_custom_event(const char* name, const char* data) override { bridge::on_custom_event(name, data); }

    bool on_message(HWND, UINT msg, WPARAM wparam, LPARAM) override { fire::on_message(msg, wparam); holsters::on_message(msg, wparam); frontgrip::on_message(msg, wparam); return behind::passes(msg, wparam); }

    void on_xinput_get_state(uint32_t* retval, uint32_t user_index, XINPUT_STATE* state) override {
        if (state == nullptr) return;
        selfprof::Scope sp_(selfprof::XINPUT);
        padhold::on_state(retval, user_index, state);   // 2026-12-20 (SH2-062): UEVR's pretend pad never lapses to "not connected" in VR
        input::on_state(*state);     // the REAL controller, for the hand modules (reload, rack, fingers)
        fingers::on_input(*state);   // the finger poses read the trigger as pulled, even when fire keeps it from the game
        buttons::on_input(*state);   // 2026-10-29: ONE layer decides what the game sees (Tefa's layout); from here on `state` is the game's
        if (user_index == 0 && places::keep_a_press((state->Gamepad.wButtons & XINPUT_GAMEPAD_A) != 0)) state->Gamepad.wButtons &= (WORD)~XINPUT_GAMEPAD_A;   // b230 (SH2-206): a placed gun is taken by us
        fire::on_input(*state);
        padhold::press_out(user_index, state);   // last: pad A for the "controller disconnected" box, only while it is up
    }

    void on_xinput_set_state(uint32_t*, uint32_t user_index, XINPUT_VIBRATION* vibration) override { rumblelog::on_set_state(user_index, vibration); }   // 2026-12-25 (SH2-126): written down only, never changed

    void on_pre_engine_tick(API::UGameEngine*, float delta) override {
        // 2026-11-13: Tefa's freeze every 4-5 s (the game drew no new picture for ~0.3 s): every long frame logged with its
        // time, to line up against the other log lines (tuning, roomscale, cutscreen, level loads)
        if (delta * 1000.0f > settings::STALL_LOG_MS && m_stalls < 500) { ++m_stalls; LOGI("%s stall: %.0f ms frame", TAG, delta * 1000.0f); }
        { selfprof::Scope sp_(selfprof::GUARDS);
        volumeguard::tick(delta);   // 2026-12-25 (SH2-079): first of all: the guard in front of the game's missing check
        modeguard::tick(delta);     // 2026-12-29 (SH2-145): the same missing game mode, one question further on
        tickguard::tick(delta);     // 2026-12-31 (SH2-145): the guard one level higher: no game mode = James's tick and the parts tick are left out
        modewatch::tick(delta);     // 2026-12-31 (SH2-145): who takes the game mode away
        endwalk::tick(delta);       // 2026-12-29 (SH2-142): the New Game crash, in the engine's own loop
        flyhold::tick(delta);   // 2026-12-22 (SH2-105): first: whether the app's camera flies, and the head kept for everything below
        }
        if (API::get()->get_local_pawn(0) != nullptr) fire::install();   // the weapon class is loaded by then
        { selfprof::Scope sp_(selfprof::FIRE); fire::tick(delta); }
        { selfprof::Scope sp_(selfprof::BUTTONS); buttons::tick(delta); padhold::tick(delta); behind::tick(delta); }   // 2026-12-20 (SH2-062): the box watch
        stuckreload::tick(delta);   // 2026-12-23 (F-554): the game's reload state never left on (before the holsters: a refused draw)
        { selfprof::Scope sp_(selfprof::HOLSTERS); holsters::tick(delta); }   // 2026-10-29: the weapons on the body (after the buttons, before the hands)
        { selfprof::Scope sp_(selfprof::HOLSTERS); ammocounter::tick(delta); }
        newgun::tick(delta);   // 2026-12-22 (SH2-107): the second-gun probe (dev only: no file, nothing)
        { selfprof::Scope sp_(selfprof::PLACES); places::tick(delta); }   // 2026-12-29 (SH2-149, SH2-185): the list of placed things: the hidden mannequin (The Twisted Nightmare only)
        { selfprof::Scope sp_(selfprof::HOLSTERS); meleesound::tick(delta); }   // 2026-12-05: the melee swing's whoosh muted, the hits kept   // 2026-12-04: the ammo counter on the right side of the gun
        { selfprof::Scope sp_(selfprof::TWOHAND); twohand::tick(delta); }    // 2026-10-31: the long gun and the map in two hands (praydog's profile)
        { selfprof::Scope sp_(selfprof::RHBOLT); rhbolt::tick(delta); }     // 2026-11-01: LT locks the rifle in the left hand, RG works its bolt (RE8's right-hand bolt)
        { selfprof::Scope sp_(selfprof::CROSSHAIR); crosshair::find(delta); fadepanel::find(delta); }   // 2026-12-20 (SH2-083): the game's HUD fade panel collapsed (the dim box after a cutscene)
        { selfprof::Scope sp_(selfprof::SCREENFX); { selfprof::Sub s_("cornermask"); cornermask::tick(delta); } { selfprof::Sub s_("wiretest"); wiretest::tick(delta); } { selfprof::Sub s_("wirestandin"); wirestandin::tick(delta); } { selfprof::Sub s_("wirepaint"); wirepaint::tick(delta); } { selfprof::Sub s_("devturn"); devturn::tick(delta); } }   // 2026-11-10: the eye-corner job's pieces on the headset (dev only: no file, nothing)
        { selfprof::Scope sp_(selfprof::SCREENFX); { selfprof::Sub s_("devcvars"); devcvars::tick(delta); } { selfprof::Sub s_("warp"); warp::tick(delta); } { selfprof::Sub s_("ghostfix"); ghostfix::tick(delta); } { selfprof::Sub s_("warpscale"); warpscale::tick(delta); } { selfprof::Sub s_("deband"); deband::tick(delta); } { selfprof::Sub s_("drawnpose"); drawnpose::tick(delta); } { selfprof::Sub s_("tuning"); tuning::tick(delta); } { selfprof::Sub s_("torch"); torch::tick(delta); } { selfprof::Sub s_("shadowlamps"); shadowlamps::tick(delta); } { selfprof::Sub s_("rdgworkers"); rdgworkers::tick(delta); } { selfprof::Sub s_("reflprobe"); reflprobe::tick(delta); } { selfprof::Sub s_("rdglist"); rdglist::tick(delta); } { selfprof::Sub s_("reflwipe"); reflwipe::tick(delta); } { selfprof::Sub s_("bouncewipe"); bouncewipe::tick(delta); } { selfprof::Sub s_("placelog"); placelog::tick(delta); } { selfprof::Sub s_("steadylight"); steadylight::tick(delta); } { selfprof::Sub s_("farstore"); farstore::tick(delta); } { selfprof::Sub s_("bounce"); bounce::tick(delta); } { selfprof::Sub s_("miststripes"); miststripes::tick(delta); } { selfprof::Sub s_("stripfill"); stripfill::tick(delta); } { selfprof::Sub s_("lightfresh"); lightfresh::tick(delta); } { selfprof::Sub s_("lightshare"); lightshare::tick(delta); } { selfprof::Sub s_("farshare"); farshare::tick(delta); } { selfprof::Sub s_("roomscale"); roomscale::tick(delta); } { selfprof::Sub s_("dlssprobe"); dlssprobe::tick(delta); } }   // 2026-11-10: the optimiser's settings file (dev only: no file, nothing)
        { selfprof::Scope sp_(selfprof::SCREENFX); { selfprof::Sub s_("cutscreen"); cutscreen::frame_begin(delta); } { selfprof::Sub s_("firstperson"); firstperson::tick(delta); } { selfprof::Sub s_("deathview"); deathview::tick(delta); } { selfprof::Sub s_("traversalview"); traversalview::tick(delta); } { selfprof::Sub s_("moveweapon"); moveweapon::tick(delta); } { selfprof::Sub s_("loadblack"); loadblack::tick(delta); } { selfprof::Sub s_("hitchlog"); hitchlog::tick(delta); } { selfprof::Sub s_("cutscreen"); cutscreen::tick(delta); } { selfprof::Sub s_("realcam"); realcam::tick(delta); } { selfprof::Sub s_("wallfade"); wallfade::tick(delta); } }   // 2026-11-12: cutscenes on a flat screen; 2026-12-05: firstperson first, it tells cutscreen whether a real cutscene camera holds the view
        { selfprof::Scope sp_(selfprof::SCREENFX); { selfprof::Sub s_("grabsoff"); grabsoff::tick(delta); } }   // 2026-12-09 (SH2-043): enemy grabs off for the ordinary enemies
        { selfprof::Scope sp_(selfprof::SCREENFX); { selfprof::Sub s_("screenfx"); screenfx::tick(delta); } { selfprof::Sub s_("hurtfx"); hurtfx::tick(delta); } { selfprof::Sub s_("camshake"); camshake::tick(delta); } }   // 2026-11-05: every blur and screen effect off in VR
        { selfprof::Scope sp_(selfprof::SCREENFX); { selfprof::Sub s_("shadows"); shadows::tick(delta); } }    // 2026-11-06: the weapon lit by the torch, the player's complete shadow (counted with the screen effects: both are once-a-second checks)
        { selfprof::Scope sp_(selfprof::DECALS); decalhide::tick(delta); }   // 2026-12-10 (SH2-049): decals nobody can see are not drawn (dev only: no file, nothing)
        { selfprof::Scope sp_(selfprof::RELOAD); reload::tick(delta); revolver::tick(delta); sawnoff::tick(delta); tommy::tick(delta); ammo::tick(delta); }   // 2026-12-22 (SH2-107): the stand-in revolver's rounds by hand
        { selfprof::Scope sp_(selfprof::RACK); rack::tick(delta); }       // sets the left-hand override the IK solve reads
        { selfprof::Scope sp_(selfprof::BRIDGE); evplink::tick(delta); }   // 2027-01-01 (SH2-105): Enhanced VR Presence's shared half: after the game's own docks, before the arm solve that reads its hold
        { selfprof::Scope sp_(selfprof::IK); smooth::tick(delta); arms::tick(delta); ik::tick(delta); }   // 2026-11-15: weapon smoothing, read inside the arm solve
        { selfprof::Scope sp_(selfprof::HANDS); hands::tick(delta); }
        { selfprof::Scope sp_(selfprof::HANDS); doorpush::tick(delta); }   // 2026-12-20 (SH2-085): a hand on a door leaf pushes that leaf
        { selfprof::Scope sp_(selfprof::FINGERS); fingers::tick(delta); }
        { selfprof::Scope sp_(selfprof::FRONTGRIP); frontgrip::tick(); }       // 2026-11-05: after the pack's finger poses: the left fingers in the game's grip on a long gun's front
        { selfprof::Scope sp_(selfprof::GHOSTHAND); ghosthand::tick(); }       // after the solves: the hands where they are drawn
        { selfprof::Scope sp_(selfprof::BRIDGE); bridge::send_grips(delta); }   // 2026-10-31 evening: the real grips to the pack's shotgun / rifle reloads and pump / bolt
        { selfprof::Scope sp_(selfprof::BRIDGE); evplink::late(); }   // 2027-01-01 (SH2-105): a pose file's fingers, after every finger pose of the game's own
        input::end_tick();
        heartbeat(delta);
    }

    void on_post_engine_tick(API::UGameEngine*, float) override { crosshair::hide(); fadepanel::hide(); }

    // after UEVR has put the held things on the controllers for this view: two hands on the long gun and the map
    void on_pre_calculate_stereo_view_offset(UEVR_StereoRenderingDeviceHandle device, int view_index, float, UEVR_Vector3f* position, UEVR_Rotatorf* rotation, bool is_double) override { deathview::on_pre_view(view_index, (void*)position, (void*)rotation, is_double); hurtfx::on_pre_view(); cutscreen::on_pre_view(view_index, (void*)position, (void*)rotation, is_double); if (is_double) realcam::on_pre_view((void*)device, (void*)position); devturn::on_pre_view(view_index, (void*)position, (void*)rotation, is_double); viewease::on_pre_view(view_index, (void*)position, is_double); headwalk::on_pre_view(view_index, (void*)position, is_double); }
    void on_post_calculate_stereo_view_offset(UEVR_StereoRenderingDeviceHandle, int view_index, float world_to_meters, UEVR_Vector3f* position, UEVR_Rotatorf* rotation, bool is_double) override { selfprof::Scope sp_(selfprof::VIEW); headwalk::on_post_view(view_index, (void*)position, is_double); realcam::on_post_view((void*)position); twohand::on_view(); rhbolt::on_view(); torch::on_post_view(view_index, (void*)position); drawnpose::on_view((void*)position, (void*)rotation, world_to_meters, is_double); decalhide::on_view((void*)position, (void*)rotation, is_double); devturn::on_post_view(view_index, (void*)position, (void*)rotation, is_double); places::wake::on_view((void*)position, (void*)rotation, is_double); }

private:
    // one line every few seconds so a run can prove the plugin is alive and what it sees
    void heartbeat(float delta) {
        ++m_frames;
        m_since_beat += delta;
        if (m_since_beat < settings::HEARTBEAT_S) return;
        const float avg_ms = m_since_beat * 1000.0f / (float)std::max<uint32_t>(1, m_frames - m_frames_at_beat);
        m_frames_at_beat = m_frames;
        m_since_beat = 0.0f;
        params::watch();
        const auto* vr = API::get()->param()->vr;
        const bool hmd = vr != nullptr && vr->is_hmd_active();
        const unsigned beat_frames = m_frames - m_last_report_frames;
        m_last_report_frames = m_frames;
        // b086 (2026-12-10): "paused yes/no" on this line, so State-o-matiC and every timing tool can tell a paused game
        // from a running one (a timing tool's own Enter opened the pause menu and five minutes of times were of a
        // paused game; Tefa: "State-o-matic is for this sort of things exactly!"). "?" = no pawn or the engine did not answer.
        const char* paused = "?";
        if (API::UObject* pawn = API::get()->get_local_pawn(0)) {
            bool p = false;
            if (ue::call_ret(ue::cdo(L"Class /Script/Engine.GameplayStatics"), L"IsGamePaused", {pawn}, p)) paused = p ? "yes" : "no";
        }
        LOGI("%s alive: frame %u, %.1f ms avg, headset %s, pawn %s, hands %s, arms %s, finger poses on %d hand(s), crosshair re-hidden %d, paused %s", TAG, m_frames, avg_ms, hmd ? "on" : "off",
             API::get()->get_local_pawn(0) != nullptr ? "yes" : "none", hands::exists() ? "made" : "not yet", ik::exists() ? "made" : "not yet", fingers::count(), crosshair::shown_again(), paused);
        LOGI("%s cost: %s", TAG, selfprof::report(beat_frames).c_str());   // 2026-11-05: our own share of each frame
    }

    int m_stalls = 0;
    uint32_t m_frames = 0, m_frames_at_beat = 0, m_last_report_frames = 0;
    float m_since_beat = 0.0f;
};

std::unique_ptr<SH2Plugin> g_plugin{new SH2Plugin()};   // constructing it registers it with the UEVR plugin base
} // namespace
