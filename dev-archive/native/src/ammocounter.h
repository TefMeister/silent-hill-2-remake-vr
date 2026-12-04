// ammocounter.h -- THE AMMO COUNTER ON THE RIGHT SIDE OF THE GUN (2026-12-04, b056).
// Tefa, 2026-12-04: "Lukasblaster7 also had the ammo counter on the right side of the gun, can you do that too".
// (The same day he left out the OTHER idea, the counter shown while the right grip is held: this one is always there
// while a gun is in the hand.)
//
// The game has its own read-out, rounds in the gun / rounds carried (RangedWeaponDetails_Widget_C, a part of its
// HUD that it shows only in its aim stance; the mod never asks for that stance, so it was never seen in VR). A second
// copy of that widget is made by the game's own widget library and put in the world by a WidgetComponent on the right
// controller, to the right of the gun, facing the player. The copy keeps itself up to date (it is the game's own
// code); we only keep it showing. Where it sits: settings.h, or sh2vr_ammocounter.txt in the profile
// (`on forward right up pitch yaw roll size`, read every 2 s).
#pragma once

namespace sh2vr::ammocounter {

void tick(float delta);   // game thread, after the holsters

} // namespace sh2vr::ammocounter
