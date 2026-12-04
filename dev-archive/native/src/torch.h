// torch.h -- THE FLASHLIGHT'S LIGHT BETWEEN THE EYES, NOT AT ONE OF THEM (2026-11-13).
// Tefa, real headset, frame warp on: the torch's shadow falls on opposite sides of the shotgun for each eye (left eye
// open: shadow on the left of the gun; right eye: on the right), "both eyes open and it gets trippy". The pack puts the
// torch's main light (SHFlashlight.LightMain) on the HEAD through UEVR's attachments, which are placed from the view
// being worked out; with the alternate-eye warp each frame is one eye, and a moved light reaches the picture a frame
// later, so every eye is lit from the OTHER eye's place [hypothesis from the source and the report; this module is the
// test]. Here, after UEVR has placed it for each view, the light is put at the middle of the two latest eye positions.
// A file sh2vr_notorchfix.txt in the profile leaves the pack's placement alone.
//
// b052 (2026-12-03, Tefa in the headset, the frame warp off): the same module now also keeps the flashlight's main
// light from casting shadows ("i want these shadows kept off please"; 1.2 ms) and holds its main and very-close
// lights at a quarter of the game's own brightness ("25% is the one, keep it"). The game writes the brightness back
// by itself now and then, so it is looked at every frame. sh2vr_torch.txt in the profile: `share shadows_off`
// (`1 0` = the game's own flashlight).
#pragma once

namespace sh2vr::torch {

void tick(float delta);                       // finds the light (game thread)
// b055 (2026-12-04): the flashlight taken in the left hand (holsters.cpp decides; the pack's own "OffHand" light
// location does the placing: the light on the left controller, its model on the left hand)
void set_in_hand(bool in_hand);
bool in_hand();
void on_post_view(int view_index, void* position);   // after UEVR's offsets: one eye's final place

} // namespace sh2vr::torch
