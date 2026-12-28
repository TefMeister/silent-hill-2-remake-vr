# 2026-12-28b: why the power lines' reflections showed only at the car park; two causes found, both built (b206, b207), not run yet

/pd, Opus, Build PC, 17:13 to 17:40, no game running (The Darkness had the PC). IDs: SH2-065, SH2-179 (F-753). Tefa: "can you work on the power
lines in sh2 across the whole game, and see why they only show in the car park at the beginning?"

## 1. Cause one: every line that loads while James walks was laid at the world's zero point

- The mod's own count of lines near James, beside the count worked out from the game's level files (`dev-archive/recon/2026-12-28-wires-whole-game/expect.py`;
  log of 2026-12-26 16:55, his walk from the car park to town) `[measured]`:

| where | the mod counted | the level files say |
| --- | --- | --- |
| car park, 8 readings | 64, 67, 67, 67, 72, 73, 63, 21 | 64, 67, 67, 67, 72, 73, 63, 21 |
| road to town, 17:12 to 17:20 | 0 every time (33 to 55 cables loaded) | 24 to 220 |
| town, 17:20 to 17:25 | 0 every time (42 to 76 cables loaded) | 158 to 457 |

- Why `[inferred-static]`, the live run proves it: a part that is loaded but not in the world yet answers 0 0 0 to "where are you?". `scan()` asked each
  cable once, in the first scan that found it, and never again. The car park already stood when James got control. After loading a save IN the town the count
  was about right (242 of 249), which is why pictures taken after a load showed lines.
- Cure (`native/src/wireplace.h`, `wirepaint.cpp` `scan()`): asked in every scan (3 s); 0 0 0 waits; moved or another mesh = laid again; gone = dropped.
  No cable of the game stands at 0 0 0 (all 1196 level files read).
- Along with it: cables that stand twice are painted once (the level file `Lamps_EastCity` holds 179 of them a second time, and after a death the old
  world's stayed: 556 counted where 198 should be); the at most 160 spans a frame are the ones whose puddle is nearest, not the ones nearest to James (in
  the busiest streets 26 to 59 spans that show in puddles 7 to 10 m ahead were thrown away).

## 2. Cause two: after a change of the inner picture size nothing was painted at all, to the end of the run

- Log of 2026-12-28 00:22: inner size 58 -> 67 at 00:44:02; from the next report on "0 views painted, 2880 skipped", 67,488 views in all `[measured, n=1 run]`.
  Two older runs lost a few thousand the same way (12-26 15:26, 12-27 00:15).
- Why: work pictures are kept per picture size, six sizes for the whole run, none ever given back. The street takes two, the inventory's small views four
  more; the next new size got none, without a word.
- Cure (`native/src/pictureseats.h`, `wirepaint_gpu.cpp`): a new size takes the seat idle longest (over 2 s, so the card is done with it); a changed picture
  format does the same; the second pass's four seats too. A warning line when under a tenth of the views are painted.
- CORRECTION to what was said earlier in this session ("the painting itself works everywhere, 0 skipped"): wrong for that run.

## 3. The table

447 meshes, 3248 spans (was 401, 3196): the loose single lines `CableX..` (46 kinds, 51 placed) are in. Still without spans: four merged bundles in East City
(01, 05, 10, 20) whose picture data the reader does not get, and five bundles that hold only clamps and boxes. `Cable_01_A..E` are straight cables up house
walls, not power lines: left out on purpose. The table is the user's own (made from their game files), never in the repo; the 401 one is kept beside it.

## 4. Desk tests and builds

`tests/wireplace_test.cpp` (18), `tests/pictureseats_test.cpp` (7), all 34 test programs pass. b206 = cause one, b207 = both, INSTALLED 17:3x. NOT RUN.

## 5. The live check, ready

1. `startsim.sh very-beginning-car-park`, then `python roadwalk.py <log of 2026-12-26 17:41> <places-static.txt>`: James taken along Tefa's own walk, his
   streets loading on the way; at 10 stops the mod's count beside the level files'. All ten the same = cause one cured.
2. The inventory opened and closed, `r.ScreenPercentage` 58 -> 67 -> 58 -> 67: the 20 s line must keep "views painted" = "passes added".
3. Pictures of puddles on the road and in town: first pass alone (as installed), then `after 2` + `runs 1` + `part 1` (note 2026-12-22b): the first pass
   does not reach the mirror-bright core of the town's puddles. Cost of each beside it. Then Tefa judges the look.

## 6. F-753, the bright flashing reflections (SH2-179): what the logs already say

- Found in the log of 2026-12-28 00:22: OFXR-Bridge off from about 00:29:43 to 00:33:00 (the frame goes from 27.8 to 15 ms and back); the two menu changes
  at 00:31:20 and 00:32:07 (our `tuning` lines put the reflection size and the bounce grid back each time), James at 20991 30744, the road to town.
- Medium -> High changes 31 engine values (compared from the lists saved 2026-12-27). First suspects `[hypothesis]`: `r.Lumen.TranslucencyReflections.FrontLayer.Allow`
  0 -> 1 (a reflection layer of its own for glass and water), `r.LumenScene.SurfaceCache.CardCaptureRefreshFraction` 0 -> 0.125 (the scene the reflections
  look at is taken again piece by piece all the time; with our CardCapturesPerFrame 300 that is 37 pieces a frame), `r.Shadow.CSM.MaxCascades` 2 -> 3.
- The wire painting did not skip or fail in those minutes. Whether OFXR-Bridge matters at all is open: it was off only while the rows were High.
- To do live: High by `profile_set.py`, stand at that spot, record, `flicker.py`; then the suspects one by one through `sh2vr_devcvars.txt`.

## 7. The live check, real headset, b207, evening of 2026-12-28: both causes cured, a third one found

**Cause 1 (lines laid at the world's zero point): cured** `[verified-live 2026-12-28, 2 runs]`. Road walk: 26/26, 36/36,
121/121, 195/195, 193/188, 162/162 spans (before: 0 everywhere but the car park). Town: 8 of 10 stops the same as the
loaded parts hold. The two short ones, (870, 47977) 201 of 240 and (-3859, 35699) 292 of 330: held there again, the
missing part (EastCity_06, EastCity_10) answers "loaded yes, visible no", so its lines are rightly not laid.
The town loads only after the big-map cutscene; a jump past it finds no streets.

**Cause 2 (nothing painted after a change of the inner size): cured** `[verified-live, n=1 run, four changes]`:
58, 67, pause menu, 58, 67: every view painted, 0 skipped. The inventory itself was not opened.

**Cause 3, new: the mod gives up on the eye for the rest of the run.** When the eye is further than 100 m from James the
place of the view's matrices is dropped and looked for again; after 200 tries `find_matrices` gave up for good. The tries were
never set back when the eye was found, so the misses of a whole run added up `[read in the code]`: a long evening could get
there without any jump.
Here my own jump (129 m) did it at 23:00:59; from then on 0 views painted, with no other sign. One older run has the same
line (2026-12-24, 17:11:49), cause not looked into. Any scene whose camera is far from James could do it `[hypothesis]`.
Put right in the running game by writing 0 over the mod's try counter and its give-up switch: found again at once,
painting back. Cured in the code by b208, section 8.
**So the flower shop comparison of four versions (`versions.py`, 23:04 to 23:06) shows four UNPAINTED pictures: void.**

**What Tefa saw, standing in the street, James at (4054, 48572):** "i'm in the right spot, and power lines are not showing".
Same view, painting back on as installed: still no line in the puddle, only the mirrored pole (the first pass does not
reach a puddle's mirror core, as noted on 2026-12-22). With `after 1`, `runs 1`, `part 1`: three thin lines run through the
puddle to the mirrored pole and two more on its left `[verified-live, n=1 spot, own eye picture]`. Tefa's look: asked.

**Also seen:** `r.ScreenPercentage 67` is put in force at the main menu, but in play the size is 58 until the settings file is
written again (both runs). One freeze of 12.2 s while loading after a far jump (n=1). Frame time at the road and in town
13.9 to 14.8 ms without OFXR-Bridge.

## 8. Tefa's look, and b208

Tefa, 23:15, walking the town in the headset with `after 1`, `runs 1`, `part 1`, with a picture of a puddle full of crossing
lines beside the mirrored pole: **"these look all good!!"** `[verified-live 2026-12-28, Tefa, b207 + those three lines]`.
Whether the lines shimmer while moving was asked and not answered separately.

**b208** `[compile-verified, 35 test programs pass, never run in the game]`: (1) that version is the default now, also with no
such lines in the settings file (`WIREPAINT_AFTER/PART/RUNS`); (2) the search for the eye never ends: 200 quick tries, then
four a second, and a find sets the count back (`eyesearch.h`, `tests/eyesearch_test.cpp`). To check in the game: the far jump
of 23:00:58 again, (870, 47977) to (-3859, 35699), and painting must be back by itself; the 20 s line says so.
