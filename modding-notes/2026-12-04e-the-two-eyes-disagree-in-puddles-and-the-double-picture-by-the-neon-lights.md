# 2026-12-04, late afternoon: the eyes disagree in the puddle; the double picture by the flickering neon lights (b057: a recorder, no cure)

Session: the same window as the day's four notes (claimed as /lm), Fable, the pretend headset, Tefa at work.
Build **b057** = b056 plus a recorder in the log. Installed, unworn.

## What Tefa said (his words), with four Virtual Desktop pictures

"the puddle right below the fire hydrant, it has slightly different images in it. this is how left and right eye
disagree on many things in the game right now, when i close one eye i see one thing, different with the other, can
you take a look at what can be causing this. oh and also thes double vision comes back with some flickering neon
lights". Pictures: `VirtualDesktop.Android-20261203-221758 / -221819` (the puddle, 2026-12-03 22:18, the town) and
`-20261204-011656 / -011700` (the double picture, 2026-12-04 01:17, a dark room with blue neon light). All four were
taken on b052 (the frame warp off): nothing built on 2026-12-04 is in them.

## 1. The puddle: each eye gets its own reflection `[inferred-static, from the board's rows SH2-033 / SH2-035; not measured today]`

Not looked at live today (no puddle stands in view at the street save). What is already known and still holds:
- With ray tracing off (Tefa's standing choice) the SHARP part of a reflection is taken from the picture already
  drawn for that eye ("screen traces"). What one eye's picture does not hold (behind something, outside its edge),
  that eye cannot reflect; it falls back to a dull, coarse reflection there. The two eyes have different pictures, so
  they fall back in different places: one eye sees the tree in the puddle, the other a grey patch.
- This is the game's own way of drawing, not a fault of the two-eye rendering: both eyes are drawn in the same frame
  since b052. A true reflection also differs between the eyes (it has depth), which is right; the patches are not.
- The known lever: `r.Lumen.Reflections.ScreenTraces 0`: both eyes then get the same dull reflection everywhere
  (consistent, less crisp). Struck off for frame rate on 2026-12-03 ("Lumen reflections off"), but never judged by
  Tefa for THIS. It waits behind a `#` in `sh2vr_devcvars.txt` beside the fog pairs: his to judge, live.
- Not known: whether a middle way exists (the same sharp reflection for both eyes would need the reflection worked
  out once for both, which this engine version does not do without ray tracing).

## 2. The double picture: what the two pictures show, what was tried, what is NOT known

Read from the pictures `[inferred from the pictures, n=2]`:
- The second picture lies only over a rectangle that ends in a straight vertical edge at about 88 % of the width;
  right of it the 3D picture goes on alone (bright blue). That rectangle is the injector's MENU LAYER (the flat sheet
  the game's HUD and menus are drawn on: 4.78 m x 2 m at 2 m, read from the simulator; its half width is 50 degrees).
- On that sheet: a darker, flat copy of the game's picture, in -011700 seen from another angle than the 3D picture
  behind it (a chair and a red case that the 3D view does not show there), plus the HUD's "Hold (triangle) to use a
  syringe" and the red hurt edge at the far left. So the player was badly hurt at that moment.
- So this is not the two eyes disagreeing and not the frame warp (off): one eye alone would see it too. Something put
  the game's flat picture, or a dark copy of it, on the menu layer.

Tried on the simulator, none reproduced it `[verified-live 2026-12-04, n=1 each]`:
- health brought to 15 by the game's own `ReceiveDamage` (the hurt material's values moved: IntensityGlobal 0.19,
  TintIntensity 0.38): nothing on the menu layer, no red edge. (Tefa switched two of the game's options off for the
  red edge this morning; their names are still owed. They may be why.)
- the hurt material's values forced up through the connector: no change (the game writes them back);
- the injector's `UI_InvertAlpha` on: no change in the simulator's picture;
- our own flat cutscene screen forced on (`sh2vr_flat.txt`): a flat screen on BLACK at 5.5 m, not this picture.
- The pack's own rules for flat screens and camera fades (`ui_parameters.json`) are all at "leave as it is".

Suspects left, in the order of the evidence:
1. the game's hurt / low-health screen effect reaching the menu layer (the red edge is on that layer too, at its left
   end: row SH2-036 asked "why at the left edge only");
2. a flat-screen switch flipping for moments at a scripted spot (our cutscene screen, or the injector's own);
3. the game's own picture effect at the flickering lights.
The log of that night was overwritten the next morning (FAULTS.md, 2026-12-04), so none can be told apart from it.

**b057, the recorder** (`cutscreen.cpp`, `watch:` lines, with the time, 400 a run): every change of the injector's
flat-screen switch and the menu layer's size, distance and head-following (and whether our cutscene screen was at
work); the game's "in a cutscene" answer going on and off; the player's health whenever it moves by 10 (read from the
component's own `HealthValue`; the game's `GetHealthValue` called from the plugin gave nothing usable). Seen working:
"health 15 (was 100): badly hurt", "flat screen false -> true ... (our cutscene screen at work)". Cost: none readable
(ours 0.38 ms a frame as before).

**What settles it:** Tefa says "now" when it happens, and where; the kept log's `watch:` and `cutscreen:` lines within
a second of that time. And his answers: was he badly hurt both times? Does it also happen at full health? With one
eye closed, is the second picture still there (it should be)?
