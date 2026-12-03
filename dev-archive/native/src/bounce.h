// bounce.h -- THE BOUNCE LIGHT OFF WHERE THE FOG IS THIN (b052, 2026-12-03).
// With the frame warp parked, 72 pictures a second has to come from settings. The largest single cost is Lumen's
// bounce light (r.Lumen.DiffuseIndirect.Allow): about a quarter of the frame. Tefa saw it off in the prison gun room,
// on the screen and in the headset: "looked really atmospheric and good", "yes still good". But under open sky it is
// wrong: the main menu "too bright", and at the town start the fog itself disappears, because the fog is lit by that
// same bounce light (pictures: modding-notes/2026-12-03c). So it is switched by place. The game does not say
// "indoors"; its weather controller sets the fog for each place, and the fog says it: thin fog (the gun room's
// VolumetricFogExtinctionScale 0.29) = off, thick fog (the town's 2.32) = on, nothing changed in between.
// [measured at two places only: every switch is logged with the value, so play collects the rest]
// sh2vr_bounce.txt in the profile: 0 = the game's own always, 1 = by the fog, 2 = always off.
#pragma once

namespace sh2vr::bounce {

void tick(float delta);   // the game thread

} // namespace sh2vr::bounce
