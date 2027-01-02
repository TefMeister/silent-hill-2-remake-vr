# 2027-01-02d: THE STRIP FILL, RUN: on the wide road the stripes go from 1.05 to 0.40 (the settings cure: 0.7; the floor: 0.2), no cost that can be measured, the light grid's fill adds nothing; b271

Row SH2-082, fault F-833. Build PC, `/lm`, Fable, 2027-01-02 15:02 to 15:23, the REAL headset on the desk, nobody wearing it.
OFXR-Bridge armed and generating (36.5 drawn / 73 shown, its status.json). Save `town-start-big-map`. Build b271, as installed by the `/pd`
session before (note `2027-01-02c`, whose section 4 is the plan this run followed). Tefa's order "please check with another window first
before starting the game" was done first: no other game was up, the one-game lock was this window's.

The run's log: the profile's `logs-kept/log-2027-01-02-1503-strip-fill-proof-b271.txt`. Pictures and kept frames: `D:/SH2 builds/sh2-082-stripfill`.

## 1. Step 1, `fog 1 test 1`, standing still: the band is there, at the RIGHT, no crash `[verified-live 2027-01-02, n=1 sitting]`

- The log: "stripfill: ON: standing in the fog function ... and the mist light grid's function", "the view read: projection at view + 0xF0
  (0.9848, 1.1696, off-centre 0.1736, 0.2111)", "our two small pictures for an engine picture of 203 x 221 x 96, format 10".
  In 20 s: 1434 calls, 1434 fills ordered, 1432 sources taken, 1432 fills done, 35800 columns written (25 a fill = an eighth of 203); every
  "left alone" count nought. No device-removed line in the whole log.
- So what note 2c section 3 left open is settled: the frame builder takes the two copy passes for a 3D picture, and the engine's copy step
  copies one cell of a 3D picture this way.
- The picture (new `recon/2027-01-02-strip-fill/bandlook.py`: 24 frames averaged, the right 1200 columns of the left eye's mist, 16 slices):
  with the test on, the two right-most slices differ from off by -13.7 and -10.2 of 255; off against off again differs by at most 4.4.
  The band is in the picture that is SHOWN, at the right edge: the order claim of note 2c section 1 holds, the columns are not mirrored.
  `test1-vs-off.png` shows it by eye (less mist in front of the shop window at the right).
- The fog's light picture is 203 columns wide, not the 223 the test program assumed (nothing depends on it).
- The left eye's finished picture is about 2120 columns wide as the burst tool sees it; a burst takes at most 48 pictures.
- Switching the file on costs one hitch (the log: "longest single job: stripfill 112.3 ms", once, then 28.8 ms once more at the next flip):
  the two calls are re-pointed with every other thread stopped. Only at a flip of the file, never in play.

## 2. Step 2, `fog 1 test 2`: the band FADES over about 30 frames: the fill is in the fog's memory `[verified-live 2027-01-02, n=3 pulses]`

New `recon/2027-01-02-strip-fill/fadelook.py` (per frame: the band's part minus its neighbour). With `test 2` the number drops in one frame
(4.6 to -0.5; 3.2 to 0.9) and climbs back over about 30 frames (-0.5, -0.2, 0.0, 0.3, 0.6, 1.0 ... 4.1). With the file away it has no such
step; with `test 1` it stays down (-3.2 to -4.4). As meant: what we write is what the fog keeps for the next frame.

## 3. Steps 3 and 4, the recipe on the wide road `[measured 2027-01-02, real headset, six bursts of 48 a run]`

`stripeshake.py <label> --place -10500 40420 92 --look 200 --walk 150 --bursts 6 --speed 300`, the switch file put in or taken away 3 s before a run.
In the order run:

| run | size a frame (of 255 at gain 2) | the six bursts |
| --- | --- | --- |
| base 1 | 1.01 | 0.89 1.72 1.03 0.77 0.93 0.72 |
| **`fog 1`** | **0.40** | 0.57 0.74 0.06 0.31 0.21 0.53 |
| base 2 | 1.27 | 1.30 0.99 0.91 1.92 0.98 1.51 |
| **`fog 1`** | **0.37** | 0.30 1.04 0.03 0.33 0.33 0.21 |
| `fog 0 grid 1` | 1.06 | 1.00 1.04 0.98 1.45 0.75 1.11 |
| `fog 1 grid 1` | 0.49 | 0.56 0.92 0.05 0.53 0.41 0.45 |
| base 3 | 0.93 | 0.46 0.43 1.05 1.41 1.08 1.16 |
| `fog 1 grid 1` | 0.25 | 0.20 0.53 0.06 0.25 0.24 0.21 |
| **`fog 1`** | **0.43** | 0.35 1.06 0.15 0.49 0.33 0.20 |
| base 4 | 0.97 | 0.38 0.62 0.85 1.28 1.49 1.21 |

- **Base 1.05 (four runs, 0.93 to 1.27); `fog 1` 0.40 (three runs, 0.37 to 0.43).** This morning on the same recipe: the settings cure of b270
  0.68 and 0.76, the floors 0.25 (the fog's light grid off) and 0.18 (walking with no shake). Above a floor of 0.2 the stripes are about
  0.85 without and about 0.2 with the fill: **about three quarters gone, against less than half for the settings cure.**
- It does NOT read under the 0.35 that was set as "a cure worth the name": 0.40. Said as measured.
- **Where the rest sits:** the second burst of the walk reads 0.74, 1.04, 0.92, 0.53, 1.06 with the fill (the others 0.03 to 0.57). In its
  three most striped frames (`burst2-base-then-fill.png`: base above, fill below) I see upright bands in the mist of the base frames and
  none in the fill's; what stands upright in the fill's frames are poles, a sign and a frozen Lying Figure in the road. `[hypothesis]` the
  measure counts those real things there; not separated by a measurement.
- **`grid 1` alone changes nothing** (1.06) with its fills done (the log: the light grid 1438 calls, 1760 fills ordered, all done; its pictures
  are 45 x 49 x 26, formats 26 and 10). Both together (0.49, 0.25; mean 0.37) is not told apart from `fog 1` alone (0.40) at this spread.
  By note 2c's reading this means the fog does not take its stripes from the grid's two time-blended pictures; the reader's finding of the
  same day (inbox `2027-01-02-reader-grid-pictures-and-margin.md`) says all four grid pictures are handed to the fog and the other pair
  (`SHLighting0/1`) is written by the same pass, at `[rbp + 0x198]` and `[rbp + 0x190]` of the grid's function, so a later build could fill
  them from the spot b271 already stands on. Not needed by these numbers: `grid 0` stays the default.
- **The diagnostic of note 2c section 4 passes:** the widest strip in the recipe's runs is 35 to 42 fog columns of 203 (25 in the test
  views), not 1 or 2; "no turn" in a quarter to a third of the calls (the shake's turning points). The view's matrices are the fog's.
  The test program's "10 to 30 of 223" is a little under what the game does at 300 degrees a second; 42 of 203 is 0.21 of the picture,
  under the `max 0.34` above which a strip is left alone. Left alone in all runs together: "a cut or jump" 6, "no fresh last frame" 2.
- The mist columns the measure finds are fewer with the fill (851 to 864 against 924 to 933): the fill changes what the measure calls
  mist a little. Not looked into.

## 4. Step 5: standing calm, the cost, the doorway `[measured 2027-01-02]`

| | off | `fog 1` | off | `fog 1` |
| --- | --- | --- | --- | --- |
| standing calm (`stillmist.py`): flicker | 0.261 | 0.357 | 0.336 | 0.278 |
| pumping | 0.092 | 0.191 | 0.177 | 0.039 |
| grain / level | 0.396 / 65.9 | 0.390 / 65.7 | 0.393 / 66.1 | 0.400 / 66.1 |
| the card's time for a frame (`gputime.py 12`), ms | 14.49 | 14.19 | 14.70 | 14.41 |

- Standing still nothing is told apart: with no turn the fill does nothing (that is its design), and the numbers say the same.
- The cost with the fill made to work on EVERY call (`fog 1 grid 1 test 1`: 25 columns in the fog's picture and the grid's, both eyes):
  14.78 and 14.56 ms against 14.24 and 14.41 with the file away. At most about 0.3 ms, inside what two off runs differ by (14.19 to 14.70
  over the sitting). The mod's own cost line does not move (0.67 to 0.73 ms a frame either way). **No cost that this can measure.**
- The doorway (`doorway.py <out> 840 645 220 110 172`, James at -8980 31482 107, F-835): base 0.95, 0.97, 0.86; `fog 1` 1.28 (its two
  bursts 1.58 and 0.98); `fog 1 grid 1` 0.81. The view is held still there, so the fill has nothing to fill; one high burst of two, not
  repeated. Not shown to change the doorway; n=1 for the 1.28.

## 5. What is NOT established

- **Nobody has worn it.** Whether the fill's one-frame smear shows (in front of a lit shop window, say) is for Tefa's eyes on the wide road.
- Up-and-down turns: the recipe shakes left and right only; "0 rows written" in every count line. The rows' path has not run once.
- Through OFXR's made-up frames: every number here is the game's own picture, before OFXR.
- The walk's second burst (section 3): real upright things or a rest of the stripes.
- A long play: 20 minutes of it, on one road. No crash in play; the crash Windows notes on the way out of the quit is the known one (F-328).

## 6. Left as found

No switch file in the profile (`sh2vr_stripfill.txt`, `sh2vr_turn.txt`, `sh2vr_miststripes.txt` all away; the log: "stripfill: off again ...
both calls put back as they were"). The game closed by its own quit; saves back, 14 files the same by hash. James was kept at 100 by
`guard.py` and the enemies stood at CustomTimeDilation 0 (3, then 4, then 6 at the doorway, as they loaded): no drop of health in the run.

Not done in this run (left in `next/`): F-835 with OFXR paused against running, F-834 the white bars made on purpose.
