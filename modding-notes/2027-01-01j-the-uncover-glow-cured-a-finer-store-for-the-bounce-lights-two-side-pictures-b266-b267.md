# 2027-01-01j: THE UNCOVER GLOW CURED: a finer store for the bounce light's two side pictures (b266, b267)

Row SH2-082. Build PC, Fable, the hand-on window of 19:15. `GATE: PD` for the reading, then the real headset lying on the desk
(nobody wearing it), DLSS on, the game's own fog, ray tracing off. Follows note `2027-01-01i` sections 9 to 14.

## 1. What the exe says (no game running)

Read with `dev-archive/recon/2026-12-31-bounce-light/fn.py` (the time blend `exe + 0x35A8D00`, the main function `exe + 0x359EC40`).
`[inferred-static 2027-01-01]`

| picture | made in the main function (call) | made in the time blend (call) | the format byte the game asks |
| --- | --- | --- | --- |
| `Lumen.ScreenProbeGather.DiffuseIndirect` | `0x35A1AAE` | `0x35A8F46` | **0x0A** = four half floats (16 bits each) |
| `...BackfaceDiffuseIndirect` | `0x35A1B6C` | `0x35A8F6B` | **0x09** = on Direct3D the small 11/11/10-bit floats |
| `...RoughSpecularIndirect` | `0x35A1BF8` | `0x35A8FBE` | **0x09** |
| `...NumHistoryFramesAccumulated`, `...FastUpdateMode` | - | `0x35A9034`, `0x35A9050` | 0x47 (one byte) |

- **Section 14 of note 2027-01-01i had the wrong picture in mind**: the main bounce picture (DiffuseIndirect) is ALREADY kept in half
  floats. The coarse store is only the two side pictures: the rough-surface shine and the light through the back of thin things.
  `bouncewipe_kind.h` called 0x09 "three half floats": wrong, corrected in b267 (0x09 and 0x1A are both the 11/11/10 format on Direct3D).
- The time blend uses two descriptions: one for DiffuseIndirect (`[rbp + 0x20]`), one shared by the other four (`[rsp + 0x70]`; the
  game rewrites its format byte itself before the frame-count picture).
- **There is no copy to keep in step.** The memory of a picture IS last frame's picture, handed on to the next frame (the end of the
  time blend queues each new picture into the eye's state; the next frame registers it and samples it). With no usable memory the
  main function's pictures are handed on instead. The only check on the memory is its size (`0x35A8E16`, `0x35A8E23`), never its
  format. Every reader samples; every writer writes through a write handle. So the format is free, as long as the main function
  and the time blend are changed alike (done: all six calls).

## 2. The switch (b266)

`bouncewipe.cpp`'s stand-in (2026-12-31) already stands in front of these very making calls, with every call's bytes checked first and
the calls written with all other threads stopped. b266 adds THE FINER STORE to it: `sh2vr_finestore.txt` in the profile with
`<main> <side>` (0 = as the game asks, 16 = half floats 0x0A, 32 = 32-bit floats 0x01; one number = both). The stand-in puts the
format byte into the game's description for the making only and puts the game's own byte back at once; a byte that is not exactly
what the game is known to ask is left alone. Read live (twice a second): on, off and on again with no restart. b266 has it OFF with
no file (nothing of the game touched). The log says, a picture: "finestore: RoughSpecularIndirect: the game asks format 0x09, made as
0x0A (finer)".
Which step runs last: the engine's own making function, with our byte. It proves itself in the log and by the numbers below.

## 3. Proof on the real headset (b266, `town-start-big-map`, memory 64 as the build has it)

**The settled picture against a raw one** (`recon/2027-01-01-uncover-glow/rawlevel.py`; mean of the lower half of each eye's picture,
of 255; switched live in one sitting). `[measured 2027-01-01, real headset, n=1 each]`

| finestore (main side) | settled, left / right | raw, left / right | settled is darker by |
| --- | --- | --- | --- |
| off (as b264) | 57.80 / 56.07 | 60.44 / 58.49 | **2.5** |
| **0 16** (only the two side pictures, half floats) | 60.72 / 58.71 | 60.69 / 58.73 | **0.0** |
| 32 32 | 60.93 / 58.93 | 60.54 / 58.55 | -0.4 |
| 16 32 | 60.59 / 58.59 | 60.44 / 58.44 | -0.15 |
| 32 16 | 60.57 / 58.75 | 60.37 / 58.38 | -0.3 |

The hypothesis of note 2027-01-01i section 13 is **proven**: the long memory sank because its store was too coarse, and the cheapest
finer store (half floats for the two side pictures) closes the whole gap. 32-bit floats add nothing. Also: since b219 the whole game's
bounce light was about 4 % darker than the game meant; with the switch it is back at the true level.

**The uncover glow** (`tools/sim/uncover.py 6 --arms`; the first reading after the hide, left / right eye, of 255; off, on, off, on in
one sitting). `[measured 2027-01-01, real headset, n=2 each]`

| finestore | run 1 | run 2 |
| --- | --- | --- |
| off | +2.73 / +2.61, under half by 1.9 s | +3.19 / +2.90, under half by 2.1 s |
| **0 16** | **-0.54 / -0.62: none** | **+0.83 / +0.56, and it does NOT fade** (6 s later still +0.64 / +0.34: a drift of the comparison picture, not a glow) |

**The cost** (`recon/2026-12-26c-breakdown/gputime.py`, 12 to 15 s each, off and on in turn): the card's whole frame off 17.26, 16.68,
17.72, 17.35, 18.12, 17.61 ms (mean 17.5); on 17.03, 17.47, 17.15, 18.63, 17.55, 18.57 ms (mean 17.7): inside the swing. The card's
memory 10.85 GB off, 10.96 GB on (+0.1 GB of 16); with `32 32` 11.4 GB. `[measured, n=6 each]`

**A pause** with the switch on (`tools/pause045.py`): both eyes clean at the pause, 4 s and 10 s into it, and in play again (SH2-045).
Pictures: `D:/SH2 builds/sh2-082-finestore/`.

**The shimmer** (`recon/2026-12-30-shimmer/shimplace.py <out> 2 base:`, SETTLE=12, the named save `room-after-garage`, the game
started and loaded WITH the switch on; on, off, on, off in one sitting, 2 rounds each; the camera stood as in note 2027-01-01i, 6 to 7 %
usable, so the numbers compare with each other only). `[measured 2027-01-01, real headset, n=4 rounds each]`

| finestore | SLOW mean | patches over 1 % | jumps |
| --- | --- | --- | --- |
| **0 16** | 0.163, 0.143, 0.153, 0.150 (mean **0.152**) | 3.9, 1.4, 1.3, 1.0 % | 0 in all |
| off (as b264) | 0.163, 0.167, 0.144, 0.177 (mean **0.163**) | 3.3, 3.0, 2.0, 2.6 % | 0 in all |

As calm as b264, if anything a shade calmer (for scale: memory 10 read 0.29 to 0.32 and 6 to 7 % in the same room that afternoon).

**b267 = b266 with the two side pictures in half floats when there is no file** (`FINESTORE_SIDE = 16`; a file with `0` = as the game
asks). Started once at `town-start-big-map`: the log's three "finestore:" lines at the first frame in play; settled against raw with
no file 60.04 / 58.15 against 60.42 / 58.42 and 60.03 / 58.10 against 60.01 / 58.18 (gap 0.3, then 0.0); with a file holding `0`
57.67 / 56.03 against 59.99 / 58.03 (the old gap, 2.2); with `0 16` 60.10 / 58.18 against 60.08 / 58.13; the glow made on purpose
-0.14 / -0.16: none. ONE odd reading, said as it is: the very first settled picture, seconds after "in play", read 57.07 / 55.41
against a raw 59.99 / 57.98 with the switch on; every reading after it was level. Taken as the scene not settled yet after the load
`[hypothesis, n=1]`; not looked into further.

## 4. What is installed, what is owed

- **b267 is installed** (`builds.py which`), built from this source. b266 (off with no file) is in the build register with its
  result. No switch file is left in the profile. Every console variable a test held was put back by its tool.
- Not worn by a person. Tefa's four looks are on the board row SH2-082; it closes on his word only.
- **Owed on the same row:** the edge line after a quick head turn (his second case). It is the same mechanism (ground uncovered at
  once), so b267 should cure it, but it was NOT made on purpose here: a script cannot turn the real headset's view (KNOWN.md,
  2026-12-22). Tefa's look (2) answers it.
- If a mark still shows somewhere: the reflections and the fog keep memories of their own in the same small format; the same
  stand-in and the same two tools (`rawlevel.py` with that step's own "no memory" setting, `uncover.py`) fit them.
- Not done: the colour test again (blue against red and green with the switch on); a long play with it on; a cutscene.
- A thing to know when comparing old pictures: from b267 the bounce-lit parts are about 4 % brighter than in b219 to b264, which is
  the level the game's own memory of 10 always had.

## 5. TEFA WORE b267 (20:37 to 20:58, real headset, the street and indoors) AND SENT TWO CLIPS

Tefa `[reported, 2027-01-01]`: "is a certain lighting layer turned off, like occlusion or something, as things look - flat, and too
bright. like almost correct but not fully"; where: "the street, indoors is fine". After the cure was switched off live at 20:48:15
(a file holding 0): "game did look better with it off though". And: "the choppy picture with lines those lines we still showing with
cure on, and the trailing is with cure on, so we gotta keep digging"; "for some reason looking around was super rough i gould see
black sides wherever i looked".

What was checked in the running game, nothing changed `[measured, 20:45]`: every bounce-light setting read the mod's own
(ScreenSpaceBentNormal 1, memory 64, the reuse rule 0.0015, Temporal 1); no layer was off. So the flatter, brighter street IS the
finer store: the full rough-surface shine back on wet ground under a bright foggy sky. It measures level with the game's own fresh
picture, and Tefa likes the darker b219 to b264 look better. HIS EYES DECIDE: the finer store must stay (no glow) and the old depth
must be given back on purpose. Not built. Ideas: each side picture alone (the switch needs a third number), a trim of the
rough-surface shine only, a little more close-range shading outdoors.
LEFT FOR HIM: `sh2vr_finestore.txt` holding 0 is in the profile, so b267 starts with the OLD look (and the uncover glow).

**The rough look-around was not the mod** `[measured, the collector's run card 2027-01-01_20-59-09]`: at 750 s into the run
(20:49:14) the whole PC's processor load went from about 30 % to 90 % and stayed there to the end, the processor at its 100 degree
limit, the card's use falling from 97 % to 75 to 90 %. The Lanes fix-round window confirmed its release test run started 20:49:10
(fault F-824). My flip at 20:48:15 is a minute earlier and is a file of one character. My own mistake: I had told Tefa that playing
during the fix round was fine.

**The clips** (`D:/Capcut export/`, one eye, 60 a second; every frame measured for its black bar by a script, the sheets of
frames 0 to 255 of the first and 0 to 63 and 256 to 319 of the second looked at by eye, the rest NOT yet: owed).
- "choppy picture and lines sh2" (682 frames): black bars up to 40 % of the picture's width on every head turn, a new game picture
  only every 5 to 8 recorded frames: the overloaded PC above. **The lines are the hard straight edges of upright hazy rectangles that
  stand at fixed places in the street** (left of the white puddle in frames 16 to 149, the same world spot from three head
  directions; several more in frames 216 to 250). They stay for the 1.4 s the head is still (frames 64 to 149) without fading. So
  they are things in the world with hard edges (the game's own fog sheets, by their look), NOT ground uncovered by the head turn,
  and the finer store has nothing to do with them. `[inferred from the picture; what they are is not proven]` Fault F-826.
  CORRECTION to section 4 and the board row: Tefa's "straight lines left by the edge of the headset" may be THESE, not a second case
  of the uncover glow.
- "trailing with cure on" (794 frames, a dark room, James's hand in front of a lit patch of floor; frames 262 to 285 cut large): the
  hand moves off the bright patch and a hand-shaped dark hole stays in the patch for about 12 frames, with speckled edges; behind the
  moving fingers a dark smear with the same speckle. That is the look of the picture's sharpening step (DLSS) holding on to the old
  picture where a moving thing has no movement told to it: the smear of SH2-170, not the bounce light's memory.
  `[inferred from the picture]` To prove: the hand's own movement marks (does our arm mesh write velocity?), and the same wave with
  the sharpening step's memory reset.
