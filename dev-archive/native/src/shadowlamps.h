// shadowlamps.h -- SHADOWS ON THE NEAREST N LAMPS ONLY (2026-12-10, b080, row SH2-049).
// At the prison armory the frame is held by the processor's RHI thread, not the card (modding-notes/2026-12-10c):
// fewer drawing commands is what pays there, and every lamp that casts shadows adds its own shadow passes. This module
// counts the room lights around James and, when asked, leaves CastShadows on only for the N nearest lamps that the game
// made cast shadows; the others get SetCastShadows(false) (the call torch.cpp makes for the flashlight). Everything we
// switched off is switched back on when the number goes to 0 or the file is removed.
//
// OFF BY DEFAULT. Switch file sh2vr_shadowlamps.txt in the profile, one number, read every check:
//   no file   nothing at all (no scan, no cost)
//   0         count only: the log says how many lamps are within 40 m, how many cast shadows, how many are fixed
//             (static / stationary) or movable; anything we had switched off goes back on
//   N > 0     keep shadows on the N nearest shadow-casting lamps (stationary and movable; static lamps have their
//             shadows baked and are left alone), off on the rest
// The flashlight's own lights are never touched (torch.cpp owns them).
#pragma once

namespace sh2vr::shadowlamps {

void tick(float delta);   // game thread

} // namespace sh2vr::shadowlamps
