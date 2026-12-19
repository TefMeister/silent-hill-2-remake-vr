// firstperson.h -- THE GAME NEVER TAKES THE CAMERA IN PLAY; VAULTS, SQUEEZES, CRAWLS AND MEMORY SPOTS IN FIRST PERSON
// (row SH2-008; Tefa 2026-11-13: "these traversals and memory spots and everything 3rd person in game, apart from
// cutscenes of course, i do want them in 1st person"; 2026-12-05, worn on b059: "game can't take control of camera in
// VR, in this game it is particularily bad when that happens"; "vaulting needs to be in first person, squeezing through
// gaps and crawling through openings as well").
//
// Built 2026-12-05 with no game running (/pd), from the exe on disk and the live measurements of 2026-11-13:
//  1. Memory spots and squeezes hand the view to the game's camera-animation actor (`SHCameraAnimationExecutive`;
//     James not the view target) [verified-live 2026-11-13]. Here: when that actor holds the view in play, the view is
//     handed straight back to James (`SetViewTargetWithBlend(pawn, 0)`), checked again at the next look, logged with
//     the before and after; if the game takes it back again and again in one go, we stop for that go and say so.
//  2. The vault through the window is reported by the game as a cutscene [verified-live 2026-11-13] and went onto the
//     flat screen in third person. A REAL cutscene's camera is a level sequence's camera actor [hypothesis: UE's
//     camera-cut track makes it the view target]; an interaction's is the camera-animation actor or James himself.
//     `real_cutscene_camera()` tells cutscreen.cpp which one it is, so only real cutscenes go flat (once flat, it
//     stays flat to the cutscene's end, as before).
//  3. The game's "look at this" turns (the view component's LookAtLocationAbsolute / LookAtRotationAbsolute /
//     LookOperationComp / LookOperationLoc / LookOperationRot) turn the player's view: in VR the world swings. They
//     are refused in play when called through the game's scripts (a hook on each; none has a "finished" signal to
//     wait for [inferred-static 2026-12-05: no such delegate name in the exe]). Turns made by the game's own C++
//     (inside a paired move) do not pass through there.
//  4. Job SH2-043's recorder (enemy grabs): the player's combat input mode is read at each look; entering the game's
//     own grab (Struggle, 17) or a paired move (SynchedAction, 16) is logged with the view's holder and every live
//     grab action of an enemy, so the first grab of the next run names what to switch off.
// Every number is in settings.h (FIRST_PERSON_*). A file sh2vr_gamecam.txt in the profile switches 1 to 3 off for an
// A/B in the headset (the recorder stays).
#pragma once

namespace sh2vr::firstperson {

void tick(float delta);
bool on();                     // 1 to 3 are working (no sh2vr_gamecam.txt, the setting on)
bool real_cutscene_camera();   // the view is held by something that is neither James nor the camera-animation actor
bool view_is_player();         // b115: the last look: James himself holds the view
const char* view_holder();     // b115: the last look's holder of the view, by name (for the cuttrace lines)
bool game_camera_go();         // the camera-animation actor wanted the view in the last second (roomscale steps aside)

} // namespace sh2vr::firstperson
