// miststripes.h -- THE UPRIGHT STRIPES IN THE MIST WHEN THE HEAD SHAKES WHILE WALKING (SH2-082, F-833, 2027-01-02, b269).
// What they are (modding-notes/2027-01-02b): every frame of a head turn uncovers a fresh strip of mist at the picture's edge (about
// 4 degrees at 36 drawn frames a second), and that strip starts at its own brightness: the fog takes its bounce light from LAST
// frame's light grid (Lumen's translucency volume), which does not reach into the strip, and that grid's cells are jittered
// differently every frame. The fog's memory (r.VolumetricFog.HistoryWeight 0.9) then keeps each strip's wrong level for about nine
// frames while it slides across the view: upright stripes with straight sides.
// The cure, measured on the real headset under Tefa's recipe (stripes.py's "size a frame": 0.4 to 0.8 -> 0.14 to 0.21 walking,
// the calm floor 0.12 to 0.16; standing still the mist as calm and as bright as before): the light grid's jitter off
// (r.Lumen.TranslucencyVolume.Temporal.Jitter 0: the strips start alike) and the fog's memory at 0.5 (a wrong strip is gone in two
// frames, not nine). The fog itself, its thickness and its light stay the game's own.
// OFF BY DEFAULT: sh2vr_miststripes.txt in the profile = on, looked at twice a second, live; it may hold "<fog memory> <jitter>"
// (default 0.5 0). The file away = the game's own two values put back (only the ones we changed).
// Which step runs last: the engine reads both values every frame when it builds the fog and the grid; the game writes its own back
// at loads, so ours are looked at again at every check. Proof: the log line carries each value before and after.
#pragma once

namespace sh2vr::miststripes {

void tick(float delta);   // game thread

} // namespace sh2vr::miststripes
