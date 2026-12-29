// settings_cutscene.h -- the numbers of the cutscene screen (cutscreen.cpp, cutevents.cpp, cutfreeze.cpp, cutfade.cpp, cutskip.cpp).
// Split move-only from settings.h on 2026-12-25 (that file was at 865 lines). Included by settings.h where the block stood.
#pragma once

namespace sh2vr::settings {

// 2026-11-12 (cutscreen.cpp): cutscenes on a flat screen in front of the player, checked this often
constexpr bool CUTSCENE_FLAT_SCREEN = true;
constexpr float CUTSCENE_CHECK_S = 0.1f;
constexpr double CUTSCENE_NEAR_CM = 80.0;           // b079: ... AND it is within this of James, sideways. Tefa worn on b077: "still see james for a few frames then it glichily gives the camera back to me"; the log: at rest 155 cm from him when the flat screen went off (first person is about 40)
constexpr double CUTSCENE_JUMP_CM = 40.0;           // ... or it has come this much nearer to him than it was at the cutscene's end
constexpr double CUTSCENE_SETTLE_CM = 2.0;          // b075: the game's camera moved less than this against James between two looks = at rest
constexpr int CUTSCENE_PLAYER_VIEW_LOOKS = 3;        // b115 (SH2-078): the game still says cutscene but James has held the view this many looks running (CUTSCENE_CHECK_S each): the cutscene is over for the flat screen
constexpr float CUTSCENE_TRACE_AFTER_S = 10.0f;      // b115 (SH2-078): the cuttrace lines run from a cutscene's start until this long after the game's flag drops
constexpr float CUTSCENE_SETTLE_MAX_S = 2.0f;
// b117 (SH2-078, Tefa 2026-12-19: "yes, add the fade to black around the switch"): the switch between the flat screen and VR
// (both ways) happens in black: the game's own camera fade to black, the switch, a hold while the injector rebuilds its
// view, then back. sh2vr_nofade.txt in the profile = no fade (to compare).
constexpr bool CUTSCENE_FADE = true;
constexpr float CUTSCENE_FADE_OUT_S = 0.25f;
constexpr float CUTSCENE_FADE_HOLD_S = 0.6f;         // black this long after our switch thread has finished (b119: 0.3 -> 0.6, Tefa: "it is ok to extend the fade")
// b119 (Tefa on b118, the monitor: "the camera got handed back about a second or less before the fade"): the game's flag drops
// exactly at the cutscene sequence's last frame (the opening: 6561 frames at 30 = 218.7 s, the flag 218.7 s), but the
// camera comes back during its last second. So the black comes this long before the sequence's end, and holds until
// the game lets go (at most CUTSCENE_EARLY_MAX_S, then it fades back in anyway).
// b216 (Tefa 2026-12-29: "fade out from a cutscene has to be shortened as much as possible, so it still masks some glitching stuff"): 1.5 -> 0.2.
// In every cutscene on the shelves the cutscene's camera holds the view until its stop (50 logs read 2026-12-29), and the stop blackens in its own frame.
// 0.2 was too tight (filmed, 1 end in 3): the injector shows the last picture it was given for about 0.25 s while it rebuilds its view, and that one
// was still half lit. 0.35 = the 0.1 s fade and a quarter second of black before the stop; and the switch itself waits for the frames below.
constexpr double CUTSCENE_FADE_LEAD_S = 0.35;
constexpr int CUTSCENE_BLACK_FRAMES = 6;             // this many fully black frames running before the flat screen goes on or off (a stop that comes without the lead; a start)
constexpr float CUTSCENE_BLACK_WAIT_MAX_S = 0.5f;    // and never waited for longer than this: the switch comes either way
constexpr float CUTSCENE_EARLY_MAX_S = 5.0f;
// b134 [ID SH2-092] (Tefa 2026-12-20, worn b131: "this way we can always have the cutscene end be black and fade the game
// world in over like 3 seconds, longer if needed"): at a cutscene's END the world fades in over this long; the flat
// screen fades out over CUTSCENE_END_FADE_OUT_S when the sequence has CUTSCENE_FADE_LEAD_S left (was 0.25 s, a cut).
// b136 (Tefa worn b135: "for cutscene end ... just a quick 0.1 second fade out for the last frame ... and then after the
// 0.1s fade out of cutscene fade the game world in in 1 second"): 3.0 -> 1.0 in, 1.2 -> 0.1 out.
constexpr float CUTSCENE_END_FADE_IN_S = 0.3f;   // b216: 1.0 -> 0.3 (as short as hides the glitch, his words above)
constexpr float CUTSCENE_END_FADE_OUT_S = 0.1f;
// b198 (Tefa 2026-12-21: "just straight black and frozen frame until back in gameplay and fade that in over 3 seconds, but so that the
// first 2 seconds are completely black and the last 1 second brings the view back"): the 2 s, counted from James being back in play
// (he holds the view and can move), which is waited for at most this long.
// b216: 2.0 -> 0.2: filmed on the pretend headset, the switch shows 0.35 s of rubbish (James from behind, the armchair, a zoomed lens, no hands) and even no hold at all hid it;
// the 0.2 s is the margin for the real headset's lower frame rate. Tried live with CUTSCENE_TUNE_FILE: "lead=0.2 hold=0.2 in=0.3" in it wins over these three, read at every cutscene's start.
constexpr float CUTSCENE_END_HOLD_S = 0.2f;
constexpr const wchar_t* CUTSCENE_TUNE_FILE = L"sh2vr_cuttune.txt";
constexpr float CUTSCENE_PLAY_WAIT_MAX_S = 4.0f;
// b199 (Tefa 2026-12-25, asked black or the game's own light colour: "game's own light"): a cutscene that fades to a light colour by itself
// ends in it (cutfade.cpp); one with a dark fade or none, and a skipped one, in black.
constexpr const wchar_t* CUTSCENE_BLACK_FILE = L"sh2vr_cutblack.txt";   // in the profile = every cutscene ends in black (to compare)
// b216 (Tefa 2026-12-29: "our mod must still fade to black, even when the game is fading to white"): never any more; the light end is kept behind this.
constexpr bool CUTSCENE_END_LIGHT = false;
// b216, the START (the same day: "we still need that original fade in to be preserved where it happens in the game, like when meeting Angela for the
// first time"): our black covers the switch, and by the time it opens the game's own fade in from its fog grey (0.19 0.20 0.20) is nearly over. So where
// the game had such a fade under our black, the black goes over into that grey first, and the picture comes in from the grey.
constexpr float CUTSCENE_START_LIGHT_FROM = 0.05f;   // how light the game's own colour must be (its blacks are 0)
constexpr float CUTSCENE_START_TO_LIGHT_S = 0.2f;    // from our black into it
constexpr float CUTSCENE_WHITE_FROM = 0.25f;                            // how light that colour must be
// b134 [ID SH2-092] (Tefa: "for skip a cutscene ... can we make this skip button dim the 2d screen as it gets full and go
// completely to 0 at 95%?"): the skip button's ring (BaseSkipWidget_BP_C, a UCWProgressWidget: its float Percent 0..1,
// read live 2026-12-20 through the connector) darkens the picture as it fills. Let go
// early and the picture comes back. The game's camera fade, so it is in the flat picture. sh2vr_noskipdim.txt = off.
constexpr bool CUTSCENE_SKIP_DIM = true;
// b135 / b136: the ring's Percent never moved, so the hold is timed here; Tefa (worn b135): "has to darken quicker, so at 50 % the
// picture is also 50% dark": black after CUTSCENE_SKIP_DARK_S.
// b198: the rules are in skiphold.h (with what the logs of 12-20 and 12-21 say). Past COMMIT_AT of the way the skip is settled and goes through
// even if the button is let go; after a let-go the game sees no press for AGAIN_S; settled and still not skipped after WAIT_MAX_S = the
// picture comes back.
constexpr float CUTSCENE_SKIP_DARK_S = 1.5f;
constexpr float CUTSCENE_SKIP_COMMIT_AT = 0.8f;
constexpr float CUTSCENE_SKIP_AGAIN_S = 2.1f;
constexpr float CUTSCENE_SKIP_WAIT_MAX_S = 5.0f;
constexpr float CUTSCENE_SKIP_BACK_S = 0.25f;
constexpr const wchar_t* CUTSCENE_SKIP_WIDGET_CLASS = L"WidgetBlueprintGeneratedClass /Game/Game/UI/Menu/MenuSkip/BaseSkipWidget_BP.BaseSkipWidget_BP_C";
// b136 (Tefa worn b135: "the cutscene started with a flicker, can you make the cutscene fade in over one second from black?"): 0.4 -> 1.0
constexpr float CUTSCENE_FADE_IN_S = 1.0f;       // the longest the flat screen waits for it after a cutscene (0 = no wait, as before)
// b119 (the build library's b119; SH2-078, Tefa on b118: "we have to figure out how to change camera from frame 1 on start
// and end when exactly when it ends"): the game's cutscene player says it itself. Its own handlers of the sequence's
// events (ACutscenePlayer::OnLevelSequenceCameraCut / Play / Pause / Stop / Finished, bound with AddDynamic, so called
// through the engine's ProcessEvent: hookable) are hooked. The first camera cut to a camera that is not James's puts the
// picture black at once, in that same frame (SetManualCameraFade), and the flat screen switches at the next tick with no
// fade-out before it. Stop / Finished (the last frame, or a skip) and the skip widget's end of its own fade-out put it
// black at once too, while the flat screen is on. CUTSCENE_EVENTS false = b118's behaviour.
constexpr bool CUTSCENE_EVENTS = true;
constexpr float CUTSCENE_START_BLACK_MAX_S = 1.5f;   // a camera cut's black gives up (fades back in) if the flat screen has not come on by then
constexpr float CUTSCENE_HEAD_WAIT_MAX_S = 3.0f;     // the fade back in at a cutscene's start waits for James's head (shadows.cpp) at most this long
constexpr float CUTSCENE_FROZEN_GRACE_S = 2.0f;     // b120: after the frozen first frame plays on, it counts as a cutscene this long while the game's own flag is still off
// b119, THE FROZEN FIRST FRAME (Tefa 2026-12-19, during the /pd: "maybe there is a way to just hold the 1st and the last
// frame of a cutscene, like freeze it. it is ok to have like a up to 5 second gap of fade to black going in and coming
// out of a cutscene if it makes it nice and smoothe experience"): the cutscene's sequence is paused at its first camera
// cut, in black, and plays on only when the fade back in begins, so it is seen from its first frame. ON by default (his
// ask); sh2vr_nocutpause.txt in the profile = off. Risks, none tried: the game's own handler of the pause runs too, and
// sound the sequence started on its own may run on (lips out of step) [hypothesis]; the log's "cutevent" lines say.
// The last frame needs no freeze: the black comes on it (Finished), and the game is past the cutscene after it.
constexpr const wchar_t* CUTSCENE_NOPAUSE_FILE = L"sh2vr_nocutpause.txt";
// b122 (SH2-081, Tefa 2026-12-19: "can the last frame of gameplay be frozen when going in to a cutscene, instead of the
// first frame of the cutscene"; "it has to be one i can look around in, otherwise a frozen still would cause motion
// sickness"; a switch beside b120's first-frame freeze: "7 ok"). The file in the profile = at a cutscene's first camera
// cut the view stays where it was on the last gameplay frame (James's camera part cut loose and pinned there, the view
// handed back to James for that frame), the world paused, the head still free; a fade to black over the frozen world,
// then b120's way on (the switch in black, the cutscene's first frame, the fade in). "2" in the file = the world keeps
// moving (no pause), the view still pinned.
constexpr const wchar_t* CUTSCENE_LASTFRAME_FILE = L"sh2vr_cutlastframe.txt";
// b135 [ID SH2-092] (Tefa worn b134: "when the picture freezes it freezes everything and everyone in it, so we have to
// make just the last frozen frame fade to black in the first 0.1 seconds, not a flash but a very quick fade ... keep
// the sound going"): no clear hold, a 0.1 s fade. The sound: sh2vr_cutlastframe.txt "2" (the world runs on) and
// sh2vr_nocutpause.txt (the cutscene plays on behind the fade), both in the profile since 2026-12-20 23:2x.
constexpr float CUTSCENE_FREEZE_HOLD_S = 0.0f;   // frozen and clear this long before the fade begins
constexpr float CUTSCENE_FREEZE_FADE_S = 0.1f;   // the fade to black over the frozen world
constexpr float CUTSCENE_FREEZE_MAX_S = 3.0f;    // a freeze still on after this is ended whatever happened (a guard)
constexpr float CUTSCENE_FREEZE_UNPAUSE_RETRY_S = 5.0f;   // b123: an unpause the game refused is tried again every frame this long
// With the sequence frozen (start) or the cutscene over (end), the black is held this long after our switch: the
// injector rebuilds its pictures and, on the frame-warp method, runs 90 frames in its fallback mode after every flat
// screen change (UEVR AFW source, VR.cpp:2777-2780) [inferred-static 2026-12-19]: that settling happens in the dark.
// Without the freeze (the off file) the start keeps CUTSCENE_FADE_HOLD_S, which costs less of the cutscene.
constexpr float CUTSCENE_SETTLE_HOLD_S = 1.5f;
// Tefa 2026-11-12: "flat screen should stay put on a floating big screen" (the injector's UI_Size / UI_Distance; play has 2 / 2)
// Tefa 2026-11-12 23:2x, first wear: "screen has to be further from me by quite a bit, at least a meter further": 3.0 -> 4.5; 2026-11-13 01:5x, second wear: "one more meter" -> 5.5
constexpr float CUTSCENE_SCREEN_SIZE = 3.5f;
constexpr float CUTSCENE_SCREEN_DISTANCE = 5.5f;
// b128 (SH2-078): when the flat screen goes off, the injector's panel shows its last flat picture (the cutscene's last
// shot) for a frame or two before it is redrawn [measured 2026-12-20b run3, n=1 picture]: the panel is shrunk to a dot
// before the switch and given its size back after this long.
constexpr float CUTSCENE_END_PANEL_DOT = 0.05f;
constexpr int CUTSCENE_END_PANEL_HOLD_MS = 150;
// shadows.cpp: the head and the game's own shadow come back this long after a cutscene began (a change on its first frames crashed the game)
// b119 (SH2-078, "why it crashed"): the crash was found the next night (modding-notes/2026-11-12c, section 2026-11-13):
// at a cutscene's start the game builds an animated copy of the material in James's EYEBALL slot; with our invisible
// material there it animated that (black eyes) and crashed (2 in 3 runs; 4 of 4 clean with the eyeballs left alone).
// b012 cured it: the eyeball slot is never touched, the eyes are hidden by bone. This 1 s wait was put in the night
// before, against a cause then not known, and is a leftover guard. Kept: whether the game builds such copies for the
// other head slots too is not known, and from b119 it is not seen (the start is black and frozen for
// CUTSCENE_SETTLE_HOLD_S = 1.5 s, and the fade back in waits for the head).
constexpr float CUTSCENE_BODY_DELAY_S = 1.0f;
// 2026-11-12 (realcam.cpp): while flat, the cutscene camera's own view angle and one picture for both eyes
constexpr bool CUTSCENE_REAL_CAMERA = true;

} // namespace sh2vr::settings
