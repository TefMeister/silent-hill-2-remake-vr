// decalhide.h -- DECALS NOBODY CAN SEE ARE NOT DRAWN (2026-12-10, b085, row SH2-049).
// At the prison armory the frame is held by the processor's RHI thread, and decals are most of its draws: about 580
// an eye, each in two passes, and Unreal never hide-tests a decal: every decal in the view's direction is drawn, walls
// or not (modding-notes/2026-12-10f). This module gives each decal the engine's OWN verdict on the surface it lies on.
//
// The rule (Tefa, 2026-12-10, on anything that shows up as James walks: "will break immersion"):
//   - a decal's SURFACES are found once, by lines along the decal's own direction: one through its middle and four
//     past its edges (the neighbours, so a decal is back before its own wall is);
//   - a decal is taken out ONLY while its whole box is inside the middle of the view (a pyramid well inside the picture), far from
//     James, its middle surface is known, every surface it has was drawn at least once, and the engine has drawn NONE
//     of them for a while (the engine's own "recently rendered" reading: it stops when a thing is hidden behind others);
//   - in every other case it is drawn as the game made it: near James, at the picture's edge or behind him (the engine
//     skips those by itself and they must be there the moment the head turns), a surface not found, a decal that moved.
// The lever is the decal's own fade size (SetFadeScreenSize): every decal of the game has the same untouched value
// (0.01, 2506 of 2506 at the armory), the engine's fade test on the render thread is the step that runs LAST and it
// can only keep our "out", never undo it; the game's own show / hide of a decal (SetVisibility) is never touched.
// Proven by hand before this was written: all 2506 out = 4950 -> 2942 draws a frame, put back = 4936.
//
// Where no line finds a surface (levels far from James have no collision loaded: 532 of the 947 decals ahead of
// the eye at the armory), every shown mesh whose box touches the decal's box counts as its surface.
// "Drawn" is the engine's stamp of when a mesh was last drawn ON SCREEN, read inside the component (its
// WasRecentlyRendered also counts shadow passes); the stamps are checked against that function on 300 surfaces
// every run before anything is taken out.
//
// MEASURED 2026-12-10 at the armory, pretend headset (modding-notes/2026-12-10g): 112 decals out, 432 fewer draws
// a frame (4922 -> 4490), 0.15 to 0.18 ms after the module's own cost (n=5). Pictures with it on and with everything
// drawn are the same block for block at 9 spots of a walk; head sweeps up to 500 degrees a second: 0 late of 12,283
// put back; the walk: 6 of 66 put back were flagged late. NOT WORN. The ceiling is low: most hidden decals are
// already skipped by the engine for being tiny on screen. A second design (an invisible test box per decal that the
// engine hide-tests, recon/2026-12-10g-decal-hide/decalhide-v2-test-boxes.cpp.txt) took 538 out but its 1830 extra
// hide-test draws made the frame 0.45 ms SLOWER: disproved, kept for the record.
//
// It proves its own effect: once a second the log says how many decals are out, and of the ones put back how many
// came back because a NEIGHBOUR was drawn first (in time) and how many only when their own middle surface already was
// (late: the decal may have shown a frame or two after its wall). cmdcount.cpp's draw counts say what it saved.
//
// OFF BY DEFAULT. Switch file sh2vr_decalhide.txt in the profile, read once a second:
//   no file                nothing at all (no scan, no cost); everything we took out is put back first
//   0                      count only: what WOULD be taken out, nothing switched
//   1 [edge] [near] [side] [updown] [quiet]   take them out. edge = how far past the decal's edges the neighbour
//                          lines go (cm), near = always drawn this near the eye (m), side / updown = the middle of
//                          the view in degrees from straight ahead, quiet = how long no surface may have been drawn
//                          on screen (s). Defaults in settings.h.
#pragma once

#include "common.h"

namespace sh2vr::decalhide {

void tick(float delta);                                                     // game thread, every frame
// 2026-12-29 (SH2-149): the same line for others (places_wake.cpp): from a to b through what can be seen, James himself never in the
// way. 1 = something is hit (`hit` = its component, or null when that is gone), 0 = nothing in between, -1 = cannot be asked
int first_hit(API::UObject* pawn, const double a[3], const double b[3], API::UObject*& hit);
void on_view(const void* position, const void* rotation, bool is_double);   // the eye's place and direction this frame

} // namespace sh2vr::decalhide
