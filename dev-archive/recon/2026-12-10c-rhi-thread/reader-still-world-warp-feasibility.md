# "The warp for the still world only, moving things drawn fresh": can we do it ourselves? (SH2-001)

From: the background reader of the 2026-12-10 live session. Nothing launched, nothing attached, no game or profile
file changed, nothing built. Files only.

Read: notes 2026-11-13d, 2026-11-22b / c, 2026-12-03 / 03b / 03c, 2026-12-04, 2026-12-10b; ENGINE-DOSSIER sections 14,
19, 22, 23, 24, 25; the board's SH2-001 rows; our own `dev-archive/native/src/` (`warpscale.cpp`, `ownmask.cpp`,
`handpaste.cpp`, `velstats.cpp`, `deband.cpp`, the plugin headers in `include/uevr/`); the rig in
`dev-archive/recon/2026-12-03-enemy-in-fog/` and `2026-12-03b-graded-bar/`.
**Not found locally:** any copy of the UEVR AFW source or of the warp's decompiled programs (the earlier readers kept
those in scratch outside git, by the permission's terms). Everything about the inside of the warp below is therefore
quoted from dossier 22 and 24, not re-read by me. **The web was not searched.**

Tags: `[measured]` = a note's own measurement, with its date; `[inferred-static]` = an earlier reader read it from
code; `[reported]` = said by someone, or public knowledge from memory; `[hypothesis]` = my guess, not checked.
Everything in sections 2 and 4 that is not a quoted measurement is my inference.

---

## 0. The answer first

- **Doable by us, with two named risks. No change to PureDark's file is needed for any of it.** `[hypothesis, built on
  measured pieces]`
- The warp already does a version of Tefa's idea in its "both" mode (3): still things from this eye's last picture,
  moving things placed fresh. What Tefa disliked is HOW it makes the moving things (single-point look-ups, a hand cut
  in two by a speed bar, a fixed 6 px band beside every cut-out). `[inferred-static, dossier 22 / 24]`
- We already own the two switches that matter: we can tell the warp exactly what counts as moving (b048,
  `[measured 2026-12-03]`), and we can repaint any pixel after it, in both eyes (b042 / b044, `[measured 2026-11-22]`).
  So "tell the warp NOTHING moves, then put the moving things on top ourselves" needs nothing from him.
- "Drawn fresh" has two meanings, and they are two different jobs:
  1. **carried fresh** (the mover taken from the eye that WAS drawn this frame, moved to the other eye's view): ours
     to build in the after-warp pass, no engine work. Risk: it is a better-made copy of what the warp does now, not
     a true second view.
  2. **really drawn** (the engine draws only hands, gun and enemies a second time for the made-up eye): possible in
     principle with a small extra camera of the engine's own; the risks are its cost and whether its picture
     matches the main one (light, fog, edge smoothing).
- **Smallest first experiment (section 4): no build.** On the pretend headset, through the connector, switch on a
  small extra camera that draws only James and one enemy, and measure two things: what it costs per frame, and
  whether its hand looks like the main picture's hand. That one number pair says whether "really drawn" is alive.

---

## 1. How the warp decides what is "moving" today

All from dossier 22 and 24 `[inferred-static 2026-11-22 / 2026-12-03]` unless tagged otherwise.

- **Only in mode 3 ("both").** Modes 1 and 2 use no motion data at all. `[inferred-static]`; that no motion setting
  changes mode 2 is `[reported, Tefa, 2026-11-13, n=1 each]`.
- **The input is the game's motion vectors** (the same picture DLSS gets), with the camera's own motion taken out,
  per pixel of the drawn eye. Depth is used only to work out the camera's part.
- **One bar for the whole picture:** `VR_AFW_IgnoreMotionThreshold` (2.5) / 2160 of the picture, about 3.1 px a tick
  at 2688 wide, tested across and up/down separately. Nearer than 0.5 m the bar rises toward 13 px at the eye.
  Beyond 0.5 m distance does not enter. No mask input exists in the call.
- **Before that, at the DLSS hook,** a second program rewrites the motion vectors using the game's velocity picture
  (`VR_AFW_FixObjectMotionVector`, and `VR_AFW_FixObjectMotionRange` = a distance in metres inside which its own bar
  is 2.5 times finer). So inside 3 m the real bar is 1.6 or 3.1 px a tick depending on whether that chain worked for
  the pixel: this is why a slow hand is speckled and a walking enemy at 4 to 8 m flips class limb by limb.
- **What a "moving" pixel gets on a made-up picture:** its PLACE from the other eye's fresh depth; its COLOUR from one
  unfiltered point of this eye's last picture, found through the velocity picture
  (`VR_AFW_FixMovingObjectBrightnessFlickering` on; off = coloured from the other eye). The old place is left as a
  hole, filled from the other eye or from this eye's old picture unmoved; a band at 6 px left and right of every
  hole is replaced too. Width fixed inside the program, no setting.
- **The motion-vector TYPE field of the call** (0 normal, 1 from the other eye, 2 "object only"): with type 2 the warp
  takes the picture's two numbers raw and only asks "over the bar?". That is the door b048 uses. `[inferred-static]`,
  then `[measured 2026-12-03, simulator, n=1 each way]`: "nothing moves" = the enemy as clean as the fog, "everything
  moves" = every made-up picture wrecked.
- The shader inputs `_IsMoving`, `_MotionScale`, `_IsUsingUEVelocity`, `_MotionVectorsType` exist in the settings block
  `[measured 2026-11-13, names only]`; what `_IsMoving` / `_IsRotating` do was never traced. **Gap.**

## 2. Three designs

What the frame warp is worth, for sizing: both eyes drawn 20.4 ms against 14.4 ms with the warp at DLSS Quality
`[measured 2026-11-10, simulator, n=1]`: about 6 ms. Outdoors without the warp the real headset sits at 16 to 17 ms
and needs 13.9 `[measured 2026-12-04, n=1 run]`. So any add-on has to cost clearly under about 2 ms to leave the idea
worth having.

### (c) Hand the warp a better "what moves" picture: BUILT (b048 / b049), ceiling known

- **Engine:** nothing new. Reads the drawn eye's depth and the velocity picture the injector already hands over.
- **Warp:** untouched. Our picture is copied over the injector's private motion-vector copy just before the call,
  type set to 2. DLSS has already read the real vectors. `[measured 2026-12-03]`
- **Cost:** one small full-picture pass at DLSS's input size; never measured apart, not visible in the logs.
  `[hypothesis: under 0.2 ms]`
- **What it achieved** `[measured 2026-12-03, simulator, about 190 clips]`: enemy at 1.5 to 3 m 4.2 odd against the
  warp's own 12.2; at 3 to 5.5 m 2.4 against 7.8; a swung hand 0.14-0.15 against 0.21-0.26.
- **Where it fell short:** (1) the clean enemy is clean because it is called STILL: it stands on every made-up
  picture and steps at half rate (carried 0.12 against 0.40); (2) anything called moving still goes through the warp's
  own moving class: in James's face no gain (10.2 against 8.9); (3) a per-pixel bar near the eye is `[disproved]`:
  a thing must be taken whole. **So (c) can choose WHICH things are dirty, it cannot make a moving thing clean.**
- **The hard part that is left:** none in code. **It was never worn.** b049 was built 2026-12-03 and the warp was
  parked the same night. Whether a stepping enemy in fog reads better than a shimmering one is still only Tefa's
  eyes (the board's top SH2-001 row).

### (a) "Nothing moves" for the warp, then OUR pass replaces the movers' pixels (carried fresh)

The warp is told nothing moves (10th number 1): it then makes one clean picture of the whole old frame, movers
included, one tick old, no holes, no bands `[measured 2026-12-03, n=1: enemy box 0.010 = the fog's own level]`.
Our after-warp pass then, only where a mover is:
1. finds the movers whole (the velocity picture's "drawn as a moving object" mark, plus the near line; or a stencil
   mark, below);
2. paints each mover at its place NOW in the made-up eye, taken from the drawn eye's fresh picture and depth, with
   filtering (the eyes differ left / right only, so the search is along one line: the same kind of stepping
   `still_src` already does);
3. erases what is left of the mover's one-tick-old copy (a thin crescent on its trailing side) from the background
   beside it or the drawn eye's fresh background.

- **Engine:** nothing, or optionally a stencil mark on James's mesh, the weapon and enemies (the engine's "custom
  depth" pass, switched per mesh by an ordinary call) so "mover" means the object and not "anything with velocity"
  (wind-blown bushes write velocity too `[hypothesis]`). The velocity picture has done so far `[measured, b048]`.
- **Warp:** untouched; settings and pictures only. Both doors are proven separately: the mask `[measured 2026-12-03]`,
  the repaint in both eyes `[measured 2026-11-22]`, the warp taking a velocity picture of ours `[measured 2026-12-03,
  n=3 series]`.
- **Cost:** the hand pass over the whole picture was 0.6 to 1.0 ms on the real headset, in boxes less
  `[measured 2026-11-22, headset lying still]`. This would be the same order. `[hypothesis: 0.5 to 1 ms]`
- **Hard parts:**
  - The mover's colour comes from the OTHER eye. The warp's own mode 1 (other eye only) was the worst of the three
    `[measured 2026-11-13, n=16 captures]`, and in fog the two eyes' 8-bit steps sit in different places
    `[inferred-static, dossier 24]`. Sides of a hand that only the made-up eye sees do not exist in the other eye's
    picture (100 to 200 px of shift at arm's length `[inferred-static, dossier 22]`). The alternative, colour from
    this eye's old picture, is what the warp does now, only filtered.
  - **Our pasted hands in mode 3 were "framey ... teleporty" for Tefa (b044, 2026-11-22) and switched off for good.**
    Why was never found (`pair.py` in mode 3 was the next step and was not done). Design (a) IS a pasted mover; it
    must not be built before that is understood.
  - A one-tick jump of the arm shows the arm twice `[measured 2026-12-03, simulator]`; (a)'s erase step would have to
    cover a whole arm, not a crescent, on such frames.
- **Honest size:** (a) is "our own version of the warp's moving class, done whole and filtered". Likely better than
  his for hands, probably not for an enemy in fog. `[hypothesis]`

### (b) The engine really draws the movers a second time, for the made-up eye (truly fresh)

An extra camera of the engine's own (a "scene capture", the same kind of object as the game's own fake mirror,
`SHFakeMirrorComponent`, which runs under the injector `[reported, notes 2026-11-12b, 2026-12-05d]`), set to draw
ONLY a list of things (James's mesh, the weapon, the flashlight, enemies in view), placed at the made-up eye with its
lens, into a picture of its own with depth. Warp told "nothing moves"; our after-warp pass lays that picture over the
made-up eye by depth and erases the stale copy as in (a).

- **Engine (UE 5.1):** a scene capture with a show-only list and a custom projection: all ordinary engine switches
  reachable by the calls the plugin already makes `[reported: engine features, from memory; NOT tried in this game]`.
  Its picture must be found as a graphics-card texture for our pass: the plugin interface hands out only the scene
  and menu targets (`get_scene_render_target`, `get_ui_render_target`, and a by-name lookup in the engine's pool)
  `[measured: API.hpp]`; reaching a capture's own target is new digging. **Gap.**
- **Warp:** untouched.
- **Cost:** unknown, and it decides everything. A capture runs the engine's whole drawing chain once more over its
  picture; with only a few meshes most pixels are empty, but the fixed steps (bounce light, fog, shadows) may still
  be paid across the whole picture. `[hypothesis: 1 to 4 ms; nobody has measured a capture in this game]`
- **Hard parts, in order:**
  1. **The look must match the main picture, 36 times a second.** The capture gets no DLSS (its edges will be raw
     where the main picture's are smoothed); its exposure and tone are its own unless forced; with the bounce light
     off in the capture (to save time) the hand is lit differently from the hand in the real frames either side: a
     flicker of the whole hand. Light on = the cost above.
  2. **Fog.** An enemy 5 m off stands IN the fog. The capture must draw the fog over it (the fog's volume per view:
     about 0.6 ms an eye `[measured 2026-11-10]`), or the enemy pops out of the fog on every second picture, which
     is the very fault this is meant to cure. Hands, under 1 m, hardly need it. **So (b) is a hands-and-gun design
     first; enemies in fog are its worst case.**
  3. The capture is aimed on the game's thread, the eye's final pose comes later; the layer needs a small turn
     correction in our pass (the numbers are in the call) `[hypothesis]`.
  4. See-through things (muzzle flash, the fog itself, particles) are not "a list of meshes".
- **What it would give if it works:** the only design where a mover on a made-up picture is a true view from that
  eye. Residue: the thin strip of background the mover uncovered since the last tick.

### Not offered

- A second, movers-only VIEW inside the main drawing (instead of a capture): it would light and fog the movers
  exactly like the main picture, but it means changing how the injector sets up the engine's views every frame and
  four DLSS memories instead of two. That is the size of our own injector. `[hypothesis]`
- Our own frame warp: Tefa's word of 2026-11-22 stands (do not build one).

## 3. What was already tried toward this (do not repeat)

| date | build | what | result |
| --- | --- | --- | --- |
| 2026-11-13 | beta 6 | modes 1 / 2 / 3 compared; mode 2 in the headset | mode 1 worst, mode 2 cleanest edges `[measured, simulator]`; shimmer "gone" but hands and pipe jump every other frame `[reported, Tefa]` |
| 2026-11-14 to 19 | b020-b033 | **our pasted hands in mode 2**: arms and weapon taken from the eye's last real picture, carried by the controller's (later: the drawn hand's) move, the warp's copy filled from the other eye | "this works well!", b032 "pretty damn good" `[reported, Tefa]`; left: a trail on quick waves, now-and-then jitter. Carrying by the raw controller is a dead end (dossier 14) |
| 2026-11-22 | b040 / b041 | **mode 3, the milestone** | "unbelievably good", dome gone, "hands do need work" `[reported, Tefa]` |
| 2026-11-22 | b042-b044 | our pasted hands in mode 3 | simulator: stripes and dots gone `[measured]`; headset: "framey ... teleporty", lines still there `[reported, Tefa]`. **Off for good; cause not found** |
| 2026-11-22 | b045 / b046 | no pasted hand; repaint only the patch the other eye cannot see, lift single dots; fog pass | ghost "noticeably weaker", dots "a lot weaker" `[reported, Tefa]`; new: enemies' outlines through the fog, the hand going dark |
| 2026-11-22, 12-03 | - | the warp's own options (object motion fix, range 1 / 8 / 10, brightness fix, ultra responsive, threshold 5 / 8 / 10 / 100) | none cures it `[measured, n=2 each]`; brightness fix off = ten times worse `[measured]` |
| 2026-12-03 | - | edge smoothing of made-up pictures | `[disproved]`: rest of the picture 4 to 8 times worse |
| 2026-12-03 | b048 | **the warp obeys our what-moves picture** (type 2) | `[measured]` both ways |
| 2026-12-03 | b049 | hard line (3) and graded bar (4) | section 2 (c). Per-pixel bar near the eye `[disproved]`. **Unworn** |
| 2026-12-03 | b051 | the dark hand | a one-tick arm jump drawn twice `[measured, simulator]`; stale velocity `[disproved]`; our repaint not the cause `[disproved]` |
| 2026-12-03 / 04 | b052 | warp parked by Tefa | "there is no way to make this not noticeable is there?" |

**The fog** runs through all of it three ways: (1) motion vectors ignore fog, so an unseen enemy is still cut out
`[inferred-static]`; (2) the fog is drawn in flat 8-bit steps that differ per eye, so any pixel borrowed from the
other eye stands out `[measured 2026-11-22 for the steps]`; (3) Tefa's own case, the outline seen BEFORE the enemy,
far off, was never reproduced on the simulator (clean at 6 to 7 m) `[measured 2026-12-03, n=1 clip]`.

**Never tried:** "nothing moves" plus a mover layer of ours over the WHOLE thing (design a); any engine-drawn mover
layer (design b); a stencil mark; b049 in the headset; Tefa's far case at 72 a second.

## 4. Verdict, and the smallest first experiment

**Verdict: doable with a named risk.** `[hypothesis]`
- The plumbing is proven and ours: the mask in, the repaint out, both eyes, no change to his file.
- **Risk 1 (design b): cost and look of the engine's second draw.** If a movers-only capture costs over about 3 ms,
  or cannot be made to look like the main picture without the bounce light, "really drawn fresh" is dead and only
  "carried fresh" (a) remains.
- **Risk 2 (designs a and b alike): a pasted mover felt "framey" in mode 3 on 2026-11-22 and nobody knows why.**
  Any mover layer inherits that until it is explained.
- Enemies in fog are the hard case for every design; hands and gun are the easy one. A mixed end state is likely:
  hands and gun fresh, enemies beyond arm's reach by b049's rule (still, stepping) if Tefa's eyes accept that.

### Experiment 1 (first; no build, pretend headset, warp OFF, about 30 minutes): what does a movers-only capture cost, and does its hand match?

Stage: the 2026-12-03b one (James on his spot, the foggy road, `enemy.py` for a Lying Figure at 2.5 m, parked 40 m
off between readings). Through the connector:
1. Make a render target at the eye's size (1280 x 1400 on the simulator; a second reading at 2048 x 2240) and a scene
   capture component on the camera: capture every frame, show-only list = James's mesh + the weapon + the enemy.
2. Frame time A / B / A (capture off / on / off, 16 s each, `aba.py`; check the game is not paused first), three ways:
   (i) as the engine sets it up; (ii) with the bounce light switched off for the capture only, if the connector can
   write its show flags; (iii) hands and weapon only, no enemy.
3. Save one capture picture and the main picture of the same moment (the engine's export call for the target; the
   usual screen grab): compare the hand's brightness and its edge, and whether the enemy is fogged.

What each outcome means:
- **(i) under about 1.5 ms and the hand within a few percent of the main picture's:** design (b) is alive. Next:
  find the capture's texture for our pass, aim it at the made-up eye, build the lay-over, score it with `series2.py`
  / `handseries.py` against settings 0 and 3 (targets: odd at or under setting 3's 4.2 at 1.5 to 3 m AND carried at
  or over the warp's own 0.40).
- **cheap only with the bounce light off, and then the hand is visibly darker or flatter:** (b) is alive for
  nothing; go to design (a).
- **over about 3 ms in every form:** (b) is closed for good; write it on the board so it is not tried again.
- **the enemy comes out without fog:** expected; it confirms enemies cannot go through (b) cheaply. Hands only.
- **the capture shows nothing, or the game crashes:** note which call; the fake mirror's own settings
  (`SHFakeMirrorComponent`) are the working example to copy.

### Experiment 2 (same start, 10 minutes, warp ON by `sh2vr_warp.txt`, existing build): the floor under any mover layer

`sh2vr_warpscale.txt` 10th number 1 ("nothing moves") against 0 and 3, the same hand swing and the same enemy rows,
four clips a setting (`handseries.py`, `series2.py`, `table.py`). Only n=1 exists for setting 1.
- The REST of the strip under setting 1 is the cleanest the still world can be: every mover design sits on it.
- The enemy box and the hand band under setting 1 are what the layer has to beat (the mover one tick old: clean but
  lagging; carried near 0).
- If the rest of the strip is NOT clean under setting 1 (odd well over the quiet 0.01 to 0.02), the still world
  itself is the problem and no mover layer will save the idea.

### Before any mover layer is built (design a or b): the b044 question

`pair.py` on the simulator in mode 3 with the 9th number on: does the pasted hand sit where the drawn eye's hand is,
tick by tick? That was the board's next step on 2026-11-22 and was skipped when the pasted hand was switched off.

### Not a simulator job, but the cheapest test of all

b049 has never been in the headset. One wear with `sh2vr_warp.txt` present and the 10th number switched 0 / 3 / 4
live (the board's top SH2-001 row) says whether "enemies still, hands whole" is already good enough, before anything
new is built.

## Not established

- Anything in section 2 (a) and (b) beyond the quoted measurements: none of it was run.
- What a scene capture costs in this game, whether its show-only list and custom projection behave under the
  injector, and how to reach its texture from our pass.
- Why the pasted hands of b044 were framey in the headset.
- Whether the velocity picture's "moving object" mark covers enemies fully and leaves bushes out (b048 used it only
  inside 1.5 m).
- The 6 ms worth of the warp rests on one pair of readings on the simulator (2026-11-10).
- The inside of the warp was not re-read today; no local copy of its source or programs exists in the repos.
