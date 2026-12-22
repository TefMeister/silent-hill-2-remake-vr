// evplink.h -- Silent Hill 2's half of Enhanced VR Presence (repo enhanced-vr-presence), first step (2026-12-22, row
// SH2-105; Tefa: "get EVP working in SH2 as a next job"). After condemned-2-vr's vr_evp_link.cpp.
//
// The app and the game share a folder of small files, `evp` beside the game's program:
//   evp.json        WRITTEN BY THE APP (at least every 0.4 s while it is open). Looked at here every 50 ms, on a
//                   thread of its own. Older than 2 s = the app is gone.
//   evp_state.json  WRITTEN HERE four times a second, ONLY WHILE THE APP IS THERE (no app = no file written, so a
//                   play session with the app closed costs nothing): the game, the tabs this mod answers, the gun
//                   in hand (0 none, 1 pistol, 2 shotgun, 3 rifle), and the head and both hands IN THE ROOM (UEVR's
//                   tracking space: metres, +Y up) as cam_w, hmd_room, gun_w, rhand_w, lhand_w.
// Nothing of the game is changed by this file: it only reads. `fly` is read from the app and reported back, not yet
// acted on (step 4).
// Off switch: a file `sh2vr_noevp.txt` in the profile = no folder, no thread, no bridge.
// Threads: tick() runs on the game thread and only copies poses into a locked snapshot; the file thread never calls
// the game or UEVR.
#pragma once

namespace sh2vr::evplink {

void start();              // once, at load
void tick(float delta);    // game thread, every tick
bool on();                 // false when switched off by the file
bool app_there();          // the app's evp.json is fresh
bool fly();                // the app says the camera flies (and is there)
void add_tab(const char* key);   // a tab of the app this mod answers ("game", "holsters"): named in the state file

} // namespace sh2vr::evplink
