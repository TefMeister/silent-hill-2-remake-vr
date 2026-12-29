# 2026-12-28c: the pulsing cupboard glass (SH2-159, F-701) is the far-light store, rebuilt every frame; F-753 is something else

Real headset, b207, OFXR-Bridge off, shaders and shadows on Medium, James at (-8122, 29859), yaw -81, pitch 4, where Tefa put
him ("i put james to where the pulsating window is"). Tefa: the pulsing glass is the cupboard's doors ("1 yes").

## 1. What was measured (`recon/2026-12-28c-glass-pulse/glasstest.py`)

Mean brightness of a pane in 16 eye pictures in a row (0.55 s apart), "jump" = mean change from one picture to the next:

| set | left eye, two panes | right eye, two panes | wall |
| --- | --- | --- | --- |
| as it is (first, last) | 8 / 8, 8 / 7 % | 16 / 17, 14 / 10 % | 0.2 % |
| the three reflection rows at the game's values (1, 5, 0.4) | 5 / 6 | 23 / 20 | 0.2 |
| **`r.Lumen.RadianceCache.Update 0`** | **0.4 / 0.4** | **0.4 / 0.3** | 0.2 |
| `r.Lumen.TranslucencyVolume.Temporal.Jitter 0` | 8 / 7 | 24 / 19 | 0.1 |
| `r.Lumen.TranslucencyReflections.MarkDownsampleFactor 1` | 5 / 5 | 17 / 15 | 0.2 |

`[measured 2026-12-28, n=1 round]`; Tefa, looking, not told which was on: **"it stopped"**, while Update 0 was in force (23:24:34 to 23:24:46).

- The planned test of note 2026-12-26b is answered: `[disproved]` our speed rows are not the cause. `r.Lumen.TranslucencyReflections.FrontLayer.Allow`
  reads 0 at Medium, so this glass never uses the reflections function; it reads its shine from the far-light store.
- Freezing the store is a finding, not a cure: far light would stay old.
- First run void for the pane boxes: rewriting `sh2vr_devcvars.txt` took the picture size from 58 to 67 (F-760) and the boxes sat beside the panes.

## 2. F-753 is another fault (SH2-179)

Tefa, asked whether the raised settings looked like this: "it was in a different spot and looked different as well, there the room was
lighting up and flashing". So: the whole room's light, not one pane. Not looked for yet.

## 3. The power lines (SH2-065)

Asked whether they stay put when moving: "power lines are great! really well done" `[verified-live 2026-12-28, Tefa, b207 with after 1, runs 1, part 1]`.

## 4. What feeds the store: 21 sets tried in all, one lever `[measured 2026-12-28, n=1 round each, 12 to 18 pictures]`

- **`r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget` 300 -> 0: still** (jump 0.3 to 1.0 %; two panes of the right eye settle
  darker, 21 and 27 instead of 29 and 36). At 30 it still jumps (11 to 16 %). The see-through grid's own budget (200 -> 0): no effect.
- No effect (the jump stays 4 to 25 %): surface light not re-lit (`DirectLighting/Radiosity.UpdateFactor` 100000), no card captures, no surface-cache
  feedback, always fine / never fine / never coarse tracing (`SupersampleTileBRDFThreshold`, the two distances), `FixedJitterIndex` 0,
  `TraceMeshSDFs` 0, the game's own `ScreenProbeGather.DownsampleFactor` 16, each eye its own blocking map (`lightshare` 0).
- So `[inferred]`: every time an OLD entry of the store is traced again it comes out different, for a reason not found; the wall, lit by many entries,
  averages it away, the glass shows one entry nearly raw. The right eye jumps about twice as much as the left, not explained.
- Open before budget 0 can be a cure: do NEW places still get their light, does light that changes (flashlight, a door opened) lag behind? Tefa's look.
  It would also save card time: the store's refresh was 0.4 to 0.9 ms on 2026-12-27 (SH2-168).

## 5. Tefa's look with the budget at 0 (23:31 to 23:41, real headset, b207)

- The cupboard glass stopped pulsing: **"1 yes"**. New rooms and the street light up as normal: "2 yeah" `[verified-live, Tefa, n=1 walk]`.
- "although the cupboard glass did have the eye difference to where the shine was in left and right eye, now i'm in a spot where a light
  reflection on the wall is doing the same thing. that was a previous fault by the way" (SH2-091's family; the spot on the wall: not noted, ask).
- **"i tried the flower shop and that was great no eye difference"**: with the budget at 0 the flower shop's eye difference (SH2-091) was gone.
- The flashlight: not looked at, the test save has none ("you have to put the old saves back for that").

## 6. The New Game crash (SH2-142, F-665): not our three guns; our head fix is the new suspect

Tefa's New Game at 23:41:59 crashed at the opening cutscene's first frame (23:42:02.5): exe + 4C60C37 <- + 49DABDD <- + 4AD784A, reading address 7.
"yeah i've had it a few times where new game crashes the game". The log, the crash report and the saves of the run are kept outside the repo.

- The three guns were NOT in the level this time `[measured]`: the suspicion of note 2026-12-26 section 6 is `[disproved]` as the only cause.
- Every New Game on the shelves, by when `shadows.cpp` (the head made invisible) had run before the first frame `[measured, 15 starts]`:
  **both of its passes (16 changes, 1 s later the 4 the game had made its own again) before it: 4 crashed of 10; only the first pass: 0 of 5.**
- `[hypothesis]` the 4 are materials the game makes at run time for the cutscene; ours put over them leaves them to be thrown away while the
  cutscene still points at them. The budget setting of section 5 was on, but the crash is older than it.
- The cure, b209 (`headhold.h`, test 6 of 6): the body is left alone while the load screen is up and in a cutscene's first second. NOT RUN.
  What a run has to show: New Game with a late key (9 s) at least 6 times without a crash (at 4 of 10 that is a 5 % chance if nothing were cured),
  the head right in the cutscene, no head in view after a load.

## 7. The crash in play, a third time (SH2-145, F-668), and what ten crashes share

b208's first start (Continue, the town start, James untouched) crashed at 23:47:26, 138 s after the game's start: exe + B8574F <- + 2AD52B3 <- + 2AD2B10
<- + 2AFCF52, reading 0xD0. The guard of SH2-079 was standing; its "the manager was missing" never came.

**All ten crashes under exe + 2AFCF52 (the streaming component's tick) came 136 to 141 s after the game's start** `[measured, n=10: seven at + 2AE8984
(12-10 to 12-19), three at + B8574F (12-26 01:49, 12-27 01:24, tonight)]`: New Game or Continue, car park or town, standing or in the cutscene. No crash
there at any other time. So it hangs on a clock, not on a place.
- `[hypothesis]` the engine's first clean-up of unused objects after the load (about 60 s apart; here James appeared at 23:46:30, the crash was 56 s later):
  something the streaming code still points at is thrown away then. To test: `obj gc` typed soon after a load, several starts; then with our own
  objects (the three guns, the shadow body) left out one at a time.
- For runs until it is cured: a start counts as up only after 150 s.

## 8. The eye difference on glass (SH2-091) is the same noise, one roll of the dice per eye

Tefa, 00:07, in the flower shop, looking at the corner pane: "they are just scattered around, but always the same spot ... it is the window at the
back, one eye has a lot of light reflecting from it, the other doesn't" (b209, budget 0). James at (3910, 50083), yaw -38; two strips of that pane,
brightness left / right eye `[measured 2026-12-29, n=1 round, 9 pictures]` (`flower-shop-corner-still-refreshing-still.jpg`):

| | strip 3 | strip 4 |
| --- | --- | --- |
| budget 0, as he stood there | 44 / 58 | 65 / 77 |
| budget 300 (the game's) | each eye jumps by itself, range 52 / 45 % | range 69 / 56 % |
| budget 0 again, 8 s later | 41 / 42 | 50 / 65 |

- Each eye keeps its own far-light store. While it refreshes, each eye's shine jumps on its own (the pulse); with the budget at 0 each eye stops on
  whatever its last trace gave, and keeps it: a steady difference, another one after each freeze.
- So "flower shop ... great no eye difference" (section 5) was chance, not a cure. Budget 0 cures the pulse only.
- What would cure both: (a) one store for both eyes (the right eye reads the left eye's; `lightshare.h` says the store sits inside each eye's record,
  not behind a pointer, so this is new work), or (b) finding why the same entry traces differently each time.

## 9. Tefa's answers, 2026-12-29 about 00:17 (real headset, b209, own saves, the prison)

- **James's head after a load (SH2-142):** "i didn't when i loaded the prison save": no head or hair seen while the save faded in, with the body left
  alone until the load screen has gone `[verified-live, Tefa, n=1]`. The New Game itself: still not run on b209.
- **The flashlight with the budget at 0 (SH2-159):** "can't see anything wrong with the flashlight". With "1 yes 2 yeah" of section 5 all three doubts of
  section 4 are answered, so the budget is a row of the build from b210 (`tuning.cpp`; `sh2vr_notune.txt` = the game's 300 again).
- **The flashlight's flick (SH2-183, F-761, on hold):** "the default brightness comes back just a flick and then powers off or dims when turning it on";
  "was always there, i just couldn't decide if i actually liked it or not". Tefa decides; nothing changed. Cause `[inferred-static]`: the game fades the
  lamp over some frames, writing its full value every frame after our tick has dimmed it (log 00:14:14: 31.9, 27.8, 23.1, 18.9, 14.9 one frame apart).
- **Where the room flashed (SH2-179, F-753):** "it was the garage?". His log of 2026-12-28 has James at the two menu changes, and for minutes around them, inside
  about 4 by 3 m at (20.8k to 21.2k, 30.6k to 30.9k, -340), level RoadToSilentHill_02: one small place on the road to town. That it is a garage: to be
  seen there `[hypothesis]`. NOT the garage door of the town (-7305, 31050).
- The older glass switch (`sh2vr_glassfix.txt`, SH2-091) is no way round the eye difference: it turned indoor glass white (F-700, Tefa 2026-12-26).

## 10. The garage, 00:28 to 00:42 (real headset, b209, Tefa): NOT reproduced; today's flashing was most likely our own snapshots

- The place is a garage indeed (a station wagon, a narrow window), James at (21022, 30818) `[verified-live]`. Reached by a **New Game, which did not
  crash**: the first one on b209 (n=1; the log shows the body left alone until 1 s into the cutscene).
- Shadows High at 00:34:56 (cascades 2 -> 3), Shaders High as well from 00:36:11 (FrontLayer 0 -> 1, card refresh 0 -> 0.125), OFXR off, budget 0. Our own
  pictures (`flashwatch.py`, 3 times 16 in 8 s, James standing) are steady.
- Tefa saw it flash ("have to move around a little ... not bright as i remembered, just flashing"), asked "or was that you taking snapshots?", and with no
  more pictures taken after 00:36:27: "it ain't doing it today anymore. so it really must have been you taking shots of the game. and nothing since you stopped".
  So the picture tool `eyeshot` can probably be SEEN in the headset `[reported, n=1; never tested on purpose]` (fault row of its own).
- **It does not explain the night before:** the log of 2026-12-28 00:22 to 00:52 has no snapshot at all `[measured]`. F-753 stays open. What differs from that night: the
  budget (0 now, 300 then), b209. NEXT (Claude alone): the garage, both rows High, budget 300, a recording of the window while James walks, NO snapshots.

## 11. The flashlight at a constant 20 % (SH2-183, F-761), b210

Tefa: "for the flashlight, i need it to be just a constant 20% strength if possible". Cause, from the log of 00:14 `[measured]` and the code: the game fades the
lamp on over 2 frames (14.9, 67.2) and off over 16 (62.5 ... 0), writing its full value in every tick; ours ran only before the tick, so those frames were drawn
at the game's value: off went 13.4 -> 62.5 -> 0. (Section 9's cure, "after the engine's tick", would have been too late: the picture is drawn inside that tick.)
Cure: the same step once more in `torch::on_post_view`, after the game's tick and before the picture (`torchdim.h`; `torchdim_test.cpp` shows the flash in the old
order and none in the new, 5 of 5) `[verified-numerically, compile-verified]`. b210 = budget 0 as a row + this; 37 test programs pass; INSTALLED 00:43, NOT RUN.
In the game: the log line "torch: a fade is over: N value(s) of the game's dimmed before the picture" with N about 34 after switching off (2 lights, 16 to 17 frames).

## 12. What Tefa's run showed besides (log of 23:49 to 00:41, read afterwards)

- **F-759 is cured** `[verified-live 2026-12-29, real headset, n=1]`: at the New Game the mod lost the eye, counted 200 misses at 00:28:01 and found it again at 00:28:12;
  every view was painted from then on. Before b208 that was the end of the reflections for the run.
- The program ends with 0xC0000409 when it is quit: as in 523 of 594 runs on the shelf `[measured]`, the known harmless one (dossier 41, F-328). Not a new crash.
- b208's crash of 23:47 (section 7) did not come on b209's start: past 141 s without it, 52 minutes in all (n=1).
- The settings file carries no test line any more: the budget 0 comes from the build (b210). `road-sawmill-gate` is a new named save, seconds past the garage.
- NEXT, pretend headset only (Tefa 2026-12-29: "you can only use pretend headset"): `claude-memory/next/silent-hill-2-remake-vr.md`, entry BH.
