// hurtfx.h -- THE GAME'S HURT COLOUR IS OFF IN VR (SH2-036, b227, 2026-12-31).
// Tefa 2026-12-04: "red lines are damage", "these need to be switched off"; and the red over the whole view while he dies (his clip of b226).
// James's health part drives one picture effect (PostprocessingDamage_Heavy) by his health: a red edge, a red cross, a tint, less colour
// and a blur outwards. At full health the game has all of them at 0 [measured 2026-12-31, note 2026-12-31c section 16].
// It writes them anew every picture, so they are put to 0 right before each picture is drawn.
#pragma once

namespace sh2vr::hurtfx {

void tick(float delta);   // finds the effect of this James, writes the log
void on_pre_view();       // before a picture's first view is drawn: after the game's own writing, before the renderer reads it

} // namespace sh2vr::hurtfx
