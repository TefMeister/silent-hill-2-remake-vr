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

## 4. What feeds the store: 17 sets tried, one lever `[measured 2026-12-28, n=1 round each, 12 pictures]`

- **`r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget` 300 -> 0: still** (jump 0.3 to 1.0 %; two panes of the right eye settle
  darker, 21 and 27 instead of 29 and 36). At 30 it still jumps (11 to 16 %). The see-through grid's own budget (200 -> 0): no effect.
- No effect (the jump stays 4 to 25 %): surface light not re-lit (`DirectLighting/Radiosity.UpdateFactor` 100000), no card captures, no surface-cache
  feedback, always fine / never fine / never coarse tracing (`SupersampleTileBRDFThreshold`, the two distances), `FixedJitterIndex` 0,
  `TraceMeshSDFs` 0, the game's own `ScreenProbeGather.DownsampleFactor` 16, each eye its own blocking map (`lightshare` 0).
- So `[inferred]`: every time an OLD entry of the store is traced again it comes out different, for a reason not found; the wall, lit by many entries,
  averages it away, the glass shows one entry nearly raw. The right eye jumps about twice as much as the left, not explained.
- Open before budget 0 can be a cure: do NEW places still get their light, does light that changes (flashlight, a door opened) lag behind? Tefa's look.
  It would also save card time: the store's refresh was 0.4 to 0.9 ms on 2026-12-27 (SH2-168).
