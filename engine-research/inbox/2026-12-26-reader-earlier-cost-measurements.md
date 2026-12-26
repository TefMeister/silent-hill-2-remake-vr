# 2026-12-26, reader: every performance cost earlier sessions measured (for checking SH2-163's new table)

From: the /lm session's one background reader. Read only: no game run, no connector call, nothing else written.
Read: `engine-research/ENGINE-DOSSIER.md` (sections 6, 9, 16, 18, 25, 26, 29), the notes in `modding-notes/` named in
each row, `dev-archive/tools/optimiser/sweep-2026-11-13-*.tsv`, `dev-archive/recon/2026-12-03c-no-warp-72/`,
`2026-12-04-fog-lines/`, `2026-12-04c-fog-grid/`, `2026-12-05-right-eye/`, and the board in claude-memory.

How to read the rows:

- **Real** = Quest 3 through Virtual Desktop, 72 Hz, frame cap **13.9 ms**. **Pretend** = the OpenXR Simulator, 90 Hz,
  frame cap **11.1 ms** (11.2 in some notes).
- A minus is a saving, a plus is a cost. "Cost of X" rows give what the frame loses when X is switched off.
- ⚠️CAP = the reading reached the cap, so the saving is cut off and under-reads.
- n = how many A/B/A rounds (or readings), as the source says. Most rows are n=1: by our own rule that is a
  measurement, not a verified fact.
- Tags are copied from the source. Where the source gave none for the single number, the section's tag is used.
- The setup changed a lot between dates (ray tracing on until 2026-11-22, frame warp on until 2026-12-03, DLSS Quality
  then Balanced, Virtual Desktop Ultra then Medium). A number is only comparable inside its own row's setup.

## 1. The table

### 1a. The big parts of the picture

| Setting or feature | Place | Headset | Saving / cost | Base frame | n | Date | Source |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Bounce light off (`r.Lumen.DiffuseIndirect.Allow 0`) | prison armory | pretend, 2048 x 2194, inner size 100 %, both eyes | -6.0 ms (24 %) `[measured]` | 25.2 | 1 | 2026-11-10 | note `2026-11-10-optimiser-step-3`, "Where the card's time goes" |
| same | armory, frame warp on, DLSS Quality | pretend | -2.6 ms (18 %) `[measured]` | 14.4 | 1 | 2026-11-10 | same note, "What costs what with the warp on" |
| same (`r.Lumen.DiffuseIndirect.Allow 1->0`) | armory, warp on, DLSS Balanced, ray tracing on | real, 2688 x 2880 | -1.3 ms ⚠️CAP (B = 13.9) `[measured]` | 15.2 | 1 | 2026-11-13 | `sweep-2026-11-13-big-items-results.tsv`; note `2026-11-13c` section 7 |
| same | armory ("Ultra load", inner 75 %) | pretend, 2048 x 2240 | -5.7 to -6.1 ms (19.4-19.7 -> 13.6-13.7) `[measured]` | 19.4-19.7 | 1-2 | 2026-12-03 | note `2026-12-03c`, "Measured" |
| same | fenced yard in the foggy town | pretend, 2048 x 2240, inner 75 % | -3.46 ms `[measured]` | 16.15 | 1 | 2026-12-04 | `sweep_yard.tsv`; note `2026-12-03c`, "The sweep" |
| same (switched ON from off) | prison gun room | pretend, same | +3.83 ms `[measured]` | 12.25 | 1 | 2026-12-04 | `sweep_prison.tsv` |
| same | armory, inner 58 %, 2048 x 2240 | pretend | -2.57 ms; also "about 2.5 to 3 ms" from 14.1 against 11.2 ⚠️CAP `[measured]` | 14.1 | 1 | 2026-12-06 | note `2026-12-06`, last two sections |
| same | armory, inner 75 % | pretend | -2.0 ms (13.8 -> 11.8) `[measured]` | 13.8 | 1 | 2026-12-10 | note `2026-12-10c` section 2 |
| same ("diagnosis") | lookout car park | real, 2112 x 2304, inner 58 % | -1.32 ms ⚠️CAP (to 13.9) `[measured]` | 15.2-16.0 | 1 | 2026-12-26 | note `2026-12-26` section 9 |
| same | town start / Martin street | real, same | -0.40 ⚠️CAP / "to 13.9" ⚠️CAP `[measured]` | 14.3 / 14.2 | 1 | 2026-12-26 | same |
| Volumetric fog off (`r.VolumetricFog 0`) | armory | pretend, 1280 x 1400 | -1.7 ms (7.6 %) `[measured]` | 22.8 | 1 | 2026-11-10 | note `2026-11-10`, first one-at-a-time table |
| same | armory, inner 100 % | pretend, 2048 x 2194 | -1.6 ms (6 %) `[measured]` | 25.2 | 1 | 2026-11-10 | same note, waterfall table |
| same | armory, warp on | pretend | -0.6 ms `[measured]` | 14.4 | 1 | 2026-11-10 | same note |
| same (`1->0`) | armory, warp on | real | -0.5 ms `[measured]` | 15.2 | 1 | 2026-11-13 | `sweep-2026-11-13-big-items-results.tsv` |
| same | a town street | pretend, 4096 x 2240 both eyes, inner 75 % | **-3.43 ms** `[measured]` | 15.85 | 1 | 2026-12-04 | `2026-12-04-fog-lines/sweep_street.tsv`; note `2026-12-04-the-fog-lines` |
| All fog off (`r.Fog 0`) | same street | pretend | -3.50 ms `[measured]` | 15.95 | 1 | 2026-12-04 | same |
| Volumetric fog off | prison gun room, flashlight on | pretend | -0.99, -1.00 ms `[measured]` | 13.1 | 2 | 2026-12-04 | `2026-12-04c-fog-grid/sweep_prison_flashlight.tsv`; note `2026-12-04d` section 3 |
| Fog off ("diagnosis") | car park / town start / Martin street | real | -0.92 / -0.40 ⚠️CAP / -0.25 ⚠️CAP `[measured]` | 15.2-16.0 / 14.3 / 14.2 | 1 | 2026-12-26 | note `2026-12-26` section 9 |
| All shadows off (`r.ShadowQuality 0`) | armory, inner 100 % | pretend | -3.8 ms (15 %) `[measured]` | 25.2 | 1 | 2026-11-10 | note `2026-11-10`, waterfall |
| same | armory, warp on | pretend | -2.25 ms (16 %) `[measured]` | 14.4 | 1 | 2026-11-10 | same |
| same, DLSS Quality at 2048 x 2194 | armory | pretend | -1.4 ms (10 %) `[measured]` | 14.1 | 1 | 2026-11-10 | same note, "what is left that a player cannot see" |
| same (`5->0`) | armory, warp on | real | -1.1 ms `[measured]` | 15.2 | 1 | 2026-11-13 | big-items sweep |
| same | armory | pretend | -1.8 ms `[measured]` | 13.7 | 1 | 2026-12-10 | note `2026-12-10c` section 3 |
| same (`3->0`, on top of the four small settings) | yard | pretend | -0.15 ms (noise) `[measured]` | 15.2 | 1 | 2026-12-04 | `sweep_yard.tsv` |
| Shadows off ("diagnosis") | car park / town start / Martin street | real | -1.10 / 0 / -0.17 `[measured]` | 15.2-16.0 / 14.3 / 14.2 | 1 | 2026-12-26 | note `2026-12-26` section 9 |
| Global distance field off (`r.AOGlobalDistanceField 0`) | armory, inner 100 % | pretend | -1.7 ms (7 %) `[measured]` | 25.2 | 1 | 2026-11-10 | note `2026-11-10`, waterfall |
| same (`1->0`) | armory, warp on, ray tracing on | real | -0.27 ms `[measured]` | 17.8 | 1 | 2026-11-13 | `sweep-2026-11-13-warp-on-results.tsv` |
| Finishing passes off (`ShowFlag.PostProcessing 0`) | armory | pretend | -1.7 ms (7 %); -0.9 with the warp `[measured]` | 25.2 / 14.4 | 1 | 2026-11-10 | note `2026-11-10` |
| Lumen reflections off (`r.Lumen.Reflections.Allow 0`) | armory | pretend | -1.0 ms (4 %); -0.5 with the warp `[measured]` | 25.2 / 14.4 | 1 | 2026-11-10 | same |
| same (`1->0`) | armory, warp on | real | -0.9 ms `[measured]` | 15.2 | 1 | 2026-11-13 | big-items sweep |
| same | town street, worn | real, Ultra | "cost nothing measurable" `[reported in the note]` | 13.9 ⚠️CAP | 1 | 2026-12-04 | note `2026-12-03c`, "00:30 to 01:20" |
| Ambient occlusion off | armory | pretend | -0.5 ms (2.2 %) at 1280 x 1400; -0.7 ms (3 %) at inner 100 %; -0.25 with the warp `[measured]` | 22.8 / 25.2 / 14.4 | 1 | 2026-11-10 | note `2026-11-10` |
| Corner shading off (`r.ContactShadows 0` + `r.AmbientOcclusionLevels 0`) | town street, worn | real, High | about -0.3 ms (off 18.0, on 18.2-18.4), "near the noise" `[measured, n=2 pairs]` | 18.0 | 2 | 2026-12-05 | note `2026-12-05c`, "The corner shading" |
| AO off ("diagnosis") | car park / town start / Martin street | real | -0.20 / -0.13 / -0.43 `[measured]` | as above | 1 | 2026-12-26 | note `2026-12-26` section 9 |
| The second eye (both eyes drawn against one eye + the warp) | armory, headset's load | pretend | about 6 to 9.5 ms: 32.5 against 23.0 (no upscaler), 20.4 against 14.4 (DLSS Quality) `[measured]` | 32.5 / 20.4 | 1 | 2026-11-10 | note `2026-11-10`, "The numbers"; restated in `2026-12-10b` section 2 |
| The WHOLE view covered by a block | armory, inner 100 % | pretend | -17.7 % (25.5 -> 21.0 ms) `[measured]` | 25.5 | 1 | 2026-11-10 | note `2026-11-10`, "The eye-corner job" |
| Outer 20 % / outer 10 % of each eye covered | same | pretend | -8.2 % / -7.3 % `[measured]` | 25.5 | 1 | 2026-11-10 | same |
| "Left with all of that off" (surfaces, geometry, the VR layer) | armory | pretend | about 8.7 ms remains `[measured]` | 25.2 | 1 | 2026-11-10 | same note, waterfall |

### 1b. Ray tracing (off for good since 2026-11-22; kept for scale)

| Setting | Place | Headset | Saving / cost | Base | n | Date | Source |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Ray tracing ON (b013) | armory | pretend | +2.1 ms (+15 %) `[measured, n=1]` | not given | 1 | 2026-11-13 | the board, ✅ row of 2026-11-13 |
| All ray tracing off (`r.Lumen.HardwareRayTracing 0`) | armory, warp on, DLSS Quality | real, 2688 x 2880 | -2.9 ms `[measured]` | 18.1 | 1 (3-4 readings) | 2026-11-13 | note `2026-11-13c` section 3 |
| Reflections off ray tracing (`r.Lumen.Reflections.HardwareRayTracing 0`) | same | real | -2.0 ms `[measured]` | 18.1 | 1 | 2026-11-13 | same |
| same, DLSS Balanced + set C | same | real | -1.05 ms `[measured]` | 15.2 | 1 | 2026-11-13 | big-items sweep |
| `r.Lumen.HardwareRayTracing 1->0`, Balanced + set C | same | real | -1.3 ms ⚠️CAP (B = 13.9) `[measured]` | 15.2 | 1 | 2026-11-13 | big-items sweep |
| Bounce light off ray tracing (`r.Lumen.ScreenProbeGather.HardwareRayTracing 0`) | same | real | -0.2 ms `[measured]` | 18.1 | 1 | 2026-11-13 | note `2026-11-13c` section 3 |
| Ray-traced reflections at half size (`r.Lumen.Reflections.DownsampleFactor 1->2`) | same | real | -1.5 / -1.4 ms `[measured]` | 18.1 / 17.8 | 1 each | 2026-11-13 | section 3; warp-on sweep |
| `r.Lumen.Reflections.MaxRoughnessToTrace 0.4->0.3` | same | real | -1.2 / -1.05 ms `[measured]` | 18.1 / 17.8 | 1 each | 2026-11-13 | same |
| Hardware ray tracing back ON | yard | pretend | +2.05 ms `[measured]` | about 16 | 1 | 2026-12-04 | note `2026-12-03c`, "The sweep" |
| Ray-traced reflections in the town | town | real | "67 -> 72 a second" `[reported: Tefa's memory note of 2026-11-22, from The Optimizer's tour; the tour's own file was not read]` ⚠️CAP | - | - | 2026-11-22 | memory note "SH2: ray tracing off for good" |

### 1c. The picture's size (DLSS level, Virtual Desktop step, the frame warp)

| Setting | Place | Headset | Saving / cost | Base | n | Date | Source |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Upscaler off -> DLSS Quality / Balanced / Performance / Ultra Performance | armory, both eyes | pretend at the headset's load | 32.5 -> 20.4 / 18.1 / 16.4 / 13.5 ms `[measured]` | 32.5 | 1 | 2026-11-10 | note `2026-11-10`, "The measurements" |
| Same levels with the frame warp | same | pretend | 23.0 -> 14.4 / 13.3 / 12.4 ms `[measured]` | 23.0 | 1 | 2026-11-10 | same note, "The numbers" |
| Inner size 100 / 75 / 50 / 35 % | armory | pretend | 25.2 / 18.8 / 14.6 / 13.8 ms: "about 12 to 13 ms does not shrink" `[measured]` | 25.2 | 1 | 2026-11-10 | same |
| Both eyes (mode 0) against the warp (mode 3), beta 6 | armory, DLSS Quality, ray tracing on | real | 27.3-29.5 against 17.0-18.9 ms `[measured]` | - | 3-4 readings | 2026-11-13 | note `2026-11-13c` section 3 |
| Inner size 66.7 -> 50 % | same, warp on | real | -3.0 ms (17.05 -> 14.1); dossier 16 gives 16.5 -> 14.1 `[measured]` | 17.05 | 1 | 2026-11-13 | section 3; dossier 16 |
| DLSS Quality / Balanced / Performance, warp on, set C | armory | real, headset on the desk | 16.2 / 15.2 / 14.5 ms `[measured, n=1 each]` | 16.2 | 1 | 2026-11-13 | section 7 |
| "Ultra load" (inner 75 %) against "Medium load" (58 %) | armory | pretend, 2048 x 2240 | 19.4-19.7 against 16.4 ms `[measured]` | 19.5 | 1-2 | 2026-12-03 | note `2026-12-03c` |
| Ultra-like against Medium-like | town start (later corrected: slot 0 is the first-encounter street) | pretend, 1280 x 1400, inner 120 / 89 % | 21.0 against 16.3 ms; with the six small ones 17.2 against 13.9 `[measured, n=1 to 2]` | 21.0 | 1-2 | 2026-12-03 | same |
| Yard at inner 75 % against 58 % | yard | pretend | 16.1 against 13.4 ms (steady) `[measured]` | 16.1 | 2 | 2026-12-04 | same, "Virtual Desktop Medium, estimated" |
| Virtual Desktop Ultra / High / Medium + Snapdragon | the same town street, not the same spot | real, worn | 16.0-16.5 / 15.6-15.9 / 14.1-14.5 ms `[measured, n=1 each]` | 16.0-16.5 | 1 | 2026-12-05 | note `2026-12-05c` |
| Inner size 30 / 40 / 58 / 66 / 75 / 87 / 100 % | armory | pretend | 13.40 / 13.40 / 13.5-13.7 / 13.57 / 13.7-13.8 / 13.95 / 14.9 ms (the processor's RHI thread was the limit there) `[measured, n=1 run]` | 13.7 | 1 | 2026-12-10 | note `2026-12-10c` section 3 |
| Inner size 58 -> 40 % | armory, bounce on | pretend | -0.72 ms `[measured]` | 14.1 | 1 | 2026-12-06 | note `2026-12-06` |
| Inner size 40 / 58 / 75 / 100 % | "town start" (slot 0) | pretend | 11.1 / 11.1 / 11.1 ⚠️CAP / 12.5 ms `[measured]` | 11.1 | 1 | 2026-12-10 | note `2026-12-10c` section 5 |
| Inner size 58 -> 50 % (below Tefa's floor) | car park / town start | real | -0.68 / -0.38 ⚠️CAP `[measured]` | 15.2-16.0 / 14.3 | 1 | 2026-12-26 | note `2026-12-26` section 9 |
| `VR_AFW_FramewarpMode` 3 -> 1; `VR_AFW_ShadingRate 4` | armory, warp on | real | -0.4; -0.5 ms `[measured]` | 17.05 | 1 | 2026-11-13 | note `2026-11-13c` section 3 |
| Native stereo fix off (`VR_NativeStereoFix`) | town street, worn | real, Medium | not measured: 13.9 both ways ⚠️CAP; Tefa: "the perfomance is great!!" `[reported]` | 13.9 | - | 2026-12-05 | note `2026-12-05c` |

### 1d. The fog's grid

| Setting | Place | Headset | Saving | Base | n | Date | Source |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `r.VolumetricFog.GridPixelSize 8->12` | armory | pretend | -0.9 ms (3.9 %); -0.3 with the warp `[measured]` | 22.8 / 14.4 | 1 | 2026-11-10 | note `2026-11-10` |
| same | armory, warp on | real | -0.43 ms `[measured]` | 17.8 | 1 | 2026-11-13 | note `2026-11-13c` section 6 |
| `GridPixelSize 8->10` | town street | pretend, 4096 x 2240 | -0.94 ms `[measured]` | 15.55 | 1 | 2026-12-04 | `sweep_street.tsv` (fog-lines) |
| `r.VolumetricFog.GridSizeZ 148->96` | armory, DLSS Quality | pretend | -1.7 % `[measured]` | 14.1 | 1 | 2026-11-10 | note `2026-11-10` |
| same | yard / prison gun room | pretend | -0.99 / -0.28 ms `[measured]` | 15.2 / 12.3 | 1 | 2026-12-04 | `sweep_yard.tsv`, `sweep_prison.tsv` |
| same | town street | pretend | -1.36 ms `[measured]` | 15.95 | 1 | 2026-12-04 | `sweep_street.tsv` |
| `GridSizeZ 148->64` | town street | pretend | -1.98 ms `[measured]` | 15.75 | 1 | 2026-12-04 | same |
| slices 96 + cells 10 / 64 + 10 / 48 + 10 | town street | pretend | -2.30 / -2.85 / -3.07 ms `[measured]` | 16.3 | 1 each | 2026-12-04 | `2026-12-04c-fog-grid/sweep_street.tsv`; note `2026-12-04d` section 3 |
| slices 96 / 64 / cells 10 / 64 + 10 | prison gun room, flashlight on | pretend | -0.30 / -0.53 / -0.28 / -0.58 ms `[measured]` | 13.1 | 1 each | 2026-12-04 | `sweep_prison_flashlight.tsv` (the first block's rows 2 to 7 are void: the pad box) |
| `r.VolumetricFog.DepthDistributionScale 32->64` | town street | pretend | -0.32 ms `[measured]` | 16.1 | 1 | 2026-12-04 | fog-grid `sweep_street.tsv` |
| `GridSizeZ 148->96`, worn | town street | real, Medium | 14.4 -> 13.9 ms ⚠️CAP; 96 -> 29: 14.0, no gain `[measured, n=1]` | 14.4 | 1 | 2026-12-05 | note `2026-12-05c` |
| cells 10 + depth 64 (from the build's 8 and 96) | car park / town start / Martin street | real | -0.20 / -0.37 ⚠️CAP / -0.48 ⚠️CAP (from 14.6) `[measured]` | as in 1a | 1 | 2026-12-26 | note `2026-12-26` section 9 |
| `r.Lumen.TranslucencyVolume.Enable 0` (the bounce light on the fog; changes the fog's light, "not offered") | several | pretend | -0.6 (armory 2026-11-10), -0.9 (town 2026-12-03), -0.46 (street 2026-12-04), -0.32 (armory 2026-12-06), -0.01 (prison 2026-12-04) `[measured]` | - | 1 each | - | the notes of those dates |

### 1e. Shadows, lamps, decals, threads ("less to draw")

| Setting | Place | Headset | Saving / cost | Base | n | Date | Source |
| --- | --- | --- | --- | --- | --- | --- | --- |
| The flashlight (toggled) | armory, warp on | pretend | 0.9 ms, of which its shadow about 0.7 `[measured, n=1]` | 14.4 | 1 | 2026-11-10 | note `2026-11-10`, "The torch" |
| The flashlight's shadows off | prison gun room | pretend | -1.2 ms `[measured]` | - | 2 | 2026-12-03 | note `2026-12-03c` |
| same, Tefa wearing | prison gun room | real, Ultra, bounce off | about 15.1 -> 13.9 ms ⚠️CAP `[measured, n=1 run]` | 15.1 | 1 | 2026-12-03 | same |
| `r.Shadow.MaxResolution 1500->1024` | armory | pretend / real | -0.3 ms (2026-11-10); -0.27 ms (2026-11-13, real) `[measured]` | 22.8 / 15.2 | 1 | 11-10, 11-13 | note `2026-11-10`; big-items sweep |
| The "six small ones" (`r.Shadow.MaxResolution 1024`, `r.ContactShadows 0`, `r.VolumetricFog.GridPixelSize 12`, `r.AmbientOcclusionLevels 0`, `r.Lumen.Reflections.Allow 0`, `r.ShadowQuality 3`) | armory / town | pretend | armory with bounce off 13.6 -> 12.2; town 21.0 -> 17.2 (Ultra-like), 16.3 -> 13.9 (Medium-like) `[measured, n=1 to 2]` | see cells | 1-2 | 2026-12-03 | note `2026-12-03c` |
| same, switched live, worn | town street | real, Ultra | 16.8 -> 13.9 ms ⚠️CAP "at once" `[measured, n=1]` (two of the six were then struck off: see list 2) | 16.8 | 1 | 2026-12-04 | same, "00:30 to 01:20" |
| `r.Shadow.CachedShadowsCastFromMovablePrimitives 1->0` | armory | pretend | -1.1, -1.03, -0.90 ms `[measured, n=3]` | 13.7 | 3 | 2026-12-10 | note `2026-12-10c` section 4 |
| same + `r.Shadow.RadiusThreshold 0.1` + `r.Shadow.PerObject 0` + `r.Nanite.MaterialVisibility 1` | armory | pretend | -1.25, -1.25 ms (13.5 -> 12.3) `[measured, n=2]` | 13.5 | 2 | 2026-12-10 | same |
| b079's "less to draw" level 2 against 0 (through `sh2vr_lessdraw.txt`) | armory | pretend | -1.3 ms (13.95 against 12.67 / 12.60) `[measured, n=1]` | 13.95 | 1 | 2026-12-10 | note `2026-12-10d` section 1 |
| b084 (level 2 + the decal mask step off) against the game's own drawing | armory | pretend | about -1.7 ms (13.57 / 13.60 against 11.95 / 11.70; close to the cap) `[measured, n=2]` | 13.6 | 2 | 2026-12-10 | note `2026-12-10g` section 1 |
| Decal mask step off (`r.Decal.StencilSizeThreshold 0.1 -> -1`) | armory | pretend | -0.67, -0.87 ms; 756 fewer draws `[measured, n=2]` | 17.2 (the PC was loaded) | 2 | 2026-12-10 | note `2026-12-10f` section 4 |
| Nearly all decals faded out (`r.Decal.FadeScreenSizeMult 0.01`; 0.1) | armory | pretend | -1.47; -0.67 ms `[measured, n=1, PC under other load]` | about 17 | 1 | 2026-12-10 | same, section 3 |
| Hidden-decal test (`decalhide.cpp`, b085) | armory | pretend | -0.15 to -0.18 ms `[measured, n=5]` | 12.5 | 5 | 2026-12-10 | note `2026-12-10g`; dossier 29 |
| `r.LightMaxDrawDistanceScale 1->3` (our lamp-pop cure); `1->2` | prison gun room | pretend | +0.47, +0.47; +0.40 ms (nothing in the yard) `[measured]` | 12.3 | 2; 1 | 2026-12-04 | `sweep_prison.tsv` |
| `r.LightMaxDrawDistanceScale 3->0.7` (b078) | armory | pretend | -1.0 ms `[measured, n=1]` | 13.7 | 1 | 2026-12-10 | note `2026-12-10c` |
| same on b079: 3 -> 2 / 1.5 / 1 | armory | pretend | -0.22 and -0.12 / -0.28 / -0.50 ms `[measured]` | 12.6 | 1 (2 twice) | 2026-12-10 | note `2026-12-10d` section 2 |
| Shadows on the nearest 8 / 4 / 2 lamps only (`shadowlamps.cpp`, b080) | armory | pretend | -0.80, -0.68 / -0.28, -0.40 / -0.42 ms `[measured n=2; base drifted up to 0.5]` | 12.4 | 2 | 2026-12-10 | note `2026-12-10e` section 2 |
| `r.AllowOcclusionQueries 0`; `r.HZBOcclusion 1` | armory | pretend | +2.5; +4.4 ms `[measured]` | 13.7 | 1 | 2026-12-10 | note `2026-12-10c` section 3 |
| Bloom off; tonemapper off (as "any pass off") | armory | pretend | -0.4; -0.3 ms `[measured]` | 13.7 | 1 | 2026-12-10 | same |
| `r.ViewDistanceScale 1->2` (Tefa's ask) | town start | pretend | +0.28 ms `[measured, n=1]` | about 12 | 1 | 2026-12-11 | note `2026-12-11` section 6 |
| `r.ViewDistanceScale 2->1` | car park / town start / Martin street | real | -0.22 / -0.25 / -0.10 ms `[measured]` | as in 1a | 1 | 2026-12-26 | note `2026-12-26` section 9 |
| The worker way (`sh2vr_rdgworkers.txt` 1) | armory | pretend | -0.67, -0.45, -0.25 ms at the fuller drawing; 0.00, -0.17 near the cap ⚠️CAP `[measured, n=3; n=2]` | 14.1-14.4; 11.8-12.0 | 3; 2 | 2026-12-11 | note `2026-12-11` section 1; dossier 29 |
| same | town start / puddle street | pretend | +0.45, +0.62, +0.68 (slower); +0.47, +0.40, +0.45 (slower) `[measured, n=3 each]` | 12.0 / 11.1 ⚠️CAP | 3 | 2026-12-11, 12-17 | note `2026-12-11` section 6; note `2026-12-17b` section 3 |
| same | town start / puddle street | real, on the desk | +0.71 / +0.76 ms (slower); with bundling -0.19 / +0.21 (nothing) `[measured, n=3 rounds, real headset]` | 14.46 / 16.52 | 3 | 2026-12-24 | note `2026-12-24-the-real-headset-run`, section 1 |
| RHI thread's share (not a switch) | armory | pretend | 12.2 ms of a 13.7 ms frame (95.5 % busy); 12.2 of 12.4 on b079 `[measured, n=1]` | 13.7 | 1 | 2026-12-10 | notes `2026-12-10c` section 3, `2026-12-10e` (c) |
| Who holds the frame (not a switch) | car park / town start / Martin street / room after the garage | real | frame 15.2-16.0 / 14.3 / 14.2 / 13.9 ⚠️CAP; card 97 / 97 / 96 / 94 %; RHI thread 9.5 / 10.5 / 10.8 / 10.3 ms: "the CARD is the limit" `[measured, n=1 reading of 20 s]` | - | 1 | 2026-12-26 | note `2026-12-26` section 9 |

### 1f. The bounce light's and the reflections' fine settings

| Setting | Place | Headset | Saving / cost | Base | n | Date | Source |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `r.Lumen.ScreenProbeGather.DownsampleFactor 16->32` (in the build since b016) | armory | pretend / real | -1.1 ms (4.3 %) at inner 100 %; -0.3 with the warp; -0.4 ms real `[measured]` | 25.2 / 14.4 / 17.8 | 1 | 11-10, 11-13 | note `2026-11-10`; warp-on sweep |
| `...TracingOctahedronResolution 8->6` | armory | pretend / real | -0.5 ms (2026-11-10); -0.05 (real, 11-13); 0.05 (12-06) `[measured]` | 25.2 / 15.2 / 14.1 | 1 | - | those notes |
| `r.Lumen.ScreenProbeGather.ScreenTraces 0` | armory / town | pretend | -1.8 (2026-12-03, n=1); 0.0 to 0.5 (town, 12-03); -0.08 / +0.07 (12-06: "the 1.8 does not hold"); +0.6 slower (12-10) `[measured]`; -0.1 real (11-13); -0.12 real car park (12-26) | - | 1 each | - | notes `2026-12-03c`, `2026-12-06`, `2026-12-10c`, `2026-12-26` |
| Set C together (reflections half size + 3 samples + both distance-field switches off + roughness 0.3 + probes 32) | armory, warp on, ray tracing on | real | -2.25 ms (18.1 -> 15.85) `[measured]`; Tefa, five flips: "i see no change" | 18.1 | 1 | 2026-11-13 | note `2026-11-13c` sections 6, 7 |
| `r.Lumen.Reflections.BilateralFilter 0`; `...ScreenSpaceReconstruction.NumSamples 5->3`; `r.LocalExposure 0`; `r.DistanceFieldAO 0` | same | real | -0.33; -0.28; -0.28; -0.25 ms `[measured]` | 17.8 | 1 | 2026-11-13 | warp-on sweep |
| `r.Lumen.Reflections.SmoothBias 0.5` | town start | pretend | cost NOT known ⚠️CAP (11.2 with every setting) | 11.2 | - | 2026-12-06 | note `2026-12-06`, "Cost: not known" |
| `r.LumenScene.SurfaceCache.CardCapturesPerFrame 150->300` (in this PC's devcvars) | town start, standing | pretend | 0.02 ms standing; moving: frames over 13.9 ms 2.0 / 0.9 / 0.8 % at 300 / 150 / 300 = no effect `[measured, n=1 each]` | - | 1 | 12-11, 12-17 | notes `2026-12-11` section 6, `2026-12-17b` section 2 |
| Light refresh held on: `r.AOGlobalDistanceFieldForceFullUpdate 1`; `r.Lumen.RadianceCache.ForceFullUpdate 1` | town | pretend, 4096 x 2240 | +10.15; +1.18 ms a frame while held `[measured, n=1 A/B/A each]` | 13.2 | 1 | 2026-12-05 | `refresh_cost.tsv`; dossier 26 |
| One blocking map shared by both eyes (b064) | - | pretend | no difference (0/1/0/1/0: 20.3 / 19.9 / 19.4 / 18.9 / 18.8, drift only) `[measured]` | about 19 | 5 phases | 2026-12-09 | note `2026-12-09b` |

### 1g. Our own code's cost

| Thing | Place | Headset | Cost | n | Date | Source |
| --- | --- | --- | --- | --- | --- | --- |
| The UEVR connector plugin | armory | pretend | about 7 ms (19 -> 12-13 ms; a processor wait) `[measured, n=2]` | 2 | 2026-11-05 | dossier 6; note `2026-11-05d` |
| same | armory, warp on | real | 0.02 ms (18.03 against 18.05) `[measured]` | 1 | 2026-11-13 | note `2026-11-13c` section 6 |
| `VR_SynchronizationMode` Early against Very Late | armory | pretend | -1.8 ms (13.0 -> 11.2 ⚠️CAP) `[measured, n=2 each]` | 2 | 2026-11-05 | dossier 6 (the profile is Very Late again since 2026-11-21, dossier 18) |
| `r.VSync 1->0` | armory | pretend | -1.2 to -1.6 ms `[measured, n=2]`; "no cost in VR" on the real headset (2026-11-13) | 2 | 2026-11-05 | note `2026-11-05c`; `2026-11-13c` section 8 |
| The whole plugin (the `cost:` line) | several | both | 0.2-0.4 ms (2026-11-05); 0.45 (12-09); 0.56-0.69 worn (12-17); 0.65-0.68, 0.73-0.79 drawing guns (real, 12-24) `[measured]` | - | - | notes of those dates |
| A failed class lookup by name | - | pretend | about 85 ms each (b055: 95 ms a frame); the crosshair one 20 ms once a second (2026-11-11) `[verified-live]` | 1 | 2026-12-04 | note `2026-12-04d` section 2; `2026-11-11` |
| The fog-lines pass (`deband.cpp`) | town street | pretend, 4096 x 2240 | +0.12 ms (15.94 -> 16.06, three rounds); real headset "about 0.2 ms" `[inferred]` | 3 | 2026-12-04 | note `2026-12-04-the-fog-lines` |
| The hands' pass over the whole picture (handpaste, warp on; idle now) | - | real, on the desk | +0.6 to 1.0 ms (13.9-14.0 ⚠️CAP -> 14.6-14.9); b045's patch refill about +0.2 `[measured]` | 2; 1 | 2026-11-22 | note `2026-11-22c` |
| The reflection wipes (SH2-045 cure, b113/b114) | paused menu | real, on the desk | 0.05 and 0.08 ms a frame (3 and 2 rounds), but "the frame time stays at 19.7 ms whatever is changed" there `[measured]` | 3; 2 | 2026-12-19 | note `2026-12-19h` |
| The wire painting (`wirepaint.cpp`) | town start; flower shop spot | real, on the desk | +0.5 ms (14.5 -> 15.0); b150 +0.70 (15.19 -> 15.89); the lean set (`after 2`, `runs 1`, `part 1`) +0.36 `[measured, 3 rounds A/B each]` | 2; 3 | 2026-12-22 | notes `2026-12-22-the-wire-painting-step`, `2026-12-22b` section 5 |
| `r.RDG.TransientAllocator 0` (b107) | - | real, on the desk | frame the same (18.6 against 18.7), +0.9 GB graphics memory, 2 crashes in 6 starts `[measured, small n]` | 2 | 2026-12-19 | note `2026-12-19-the-right-eyes-mess`, section 4 |
| Discord's overlay hook; the pretend headset's own preview | armory | pretend | 0.32 ms; about 1.0 ms of the RHI thread a frame `[measured, 7554 samples]` | 1 | 2026-12-10 | note `2026-12-10f` section 2 |

### 1h. Stutter while moving (not a steady cost)

| What | Place | Headset | Result | n | Date | Source |
| --- | --- | --- | --- | --- | --- | --- |
| Frames over 13.9 ms, walking and running | puddle street | pretend | 3.4 % on new ground, then 2.0, 0.9, 0.8 % on the same ground; standing 3 min: 0.15 % `[measured, n=1 each]` | 1 | 2026-12-17 | note `2026-12-17b` section 2 |
| Stalls of 115-170 ms | the town, worn, 21 Sacraments on | real | 33 in 45 minutes `[measured]` | 1 | 2026-11-22 | the board, SH2-015; note `2026-11-22c` |
| Car-park path, frames of 14 ms or more | lookout car park | pretend | 8.6 / 7.9 / 7.1 % as it is; the three streaming limits down: 41.7 / 42.2 / 17.3 % `[measured, n=1 each]` | 1 | 2026-12-26 | note `2026-12-26` section 2 |
| Car-park path, base pace and frames of 22 ms or more | lookout car park | real, on the desk | 15.9-16.5 ms average standing and running; 0.4-1.8 % on new ground, 0.3-0.6 % on known `[measured, n=1 start each]` | 1 | 2026-12-26 | same, section 8 |

### 1i. Places as a whole (base readings, for comparing the new table's base)

| Place | Headset, setup | Frame | Date | Source |
| --- | --- | --- | --- | --- |
| armory, upscaler off, both eyes | real | 33.5 ms `[measured, n=1]` | 2026-11-06 | note `2026-11-10` |
| town start / armory / room after the garage, warp on, ray tracing off (b038) | real, on the desk | 72.0 / 71.7 / 72.0 a second ⚠️CAP; slowest 1 %: 66.5 / 58.5 / 66.4; card 74 / 95 / 86 % `[measured, n=2 per row]` | 2026-11-22 | note `2026-11-22-start-crash-is-not-window-view`, "15:26 to 16:25" |
| town street, warp off, bounce on | real, Ultra, worn | 16.8 ms standing; minute means 14.0-17.1 `[measured]` | 2026-12-04 | note `2026-12-03c` |
| town street, High | real, worn | 16.1-16.9 ms ("not comparable" with the Ultra run, the note says) | 2026-12-04 | same |
| town start / puddle street (b179, Balanced) | real, on the desk | 14.46 / 16.52 ms `[measured, n=3 rounds]` | 2026-12-24 | note `2026-12-24` |
| car park / town start / Martin street / room after the garage (b199, 2112 x 2304, inner 58 %) | real, on the desk | 15.2-16.0 / 14.3 / 14.2 / 13.9 ⚠️CAP `[measured]` | 2026-12-26 | note `2026-12-26` section 9 |

## 2. Settings measured as giving nothing, and dead ends

### 2a. Nothing (inside the noise; the noise was about 0.25 ms on the pretend headset sweeps)

- The engine's quality groups `sg.ShadowQuality`, `sg.GlobalIlluminationQuality`, `sg.ReflectionQuality`,
  `sg.EffectsQuality`, `sg.PostProcessQuality`, `sg.ShadingQuality`, `sg.FoliageQuality`, 3 -> 2 and 3 -> 1: within
  0.15 ms, twelve changes `[measured 2026-11-13, real headset]` (`sweep-2026-11-13-quality-groups-results.tsv`;
  dossier 16).
- 50 of the 55 settings of the yard sweep, under 0.25 ms each `[measured 2026-12-04, pretend, n=1 A/B/A each]`
  (`sweep_yard.tsv`): `r.ViewDistanceScale` 0.6 and 0.4, `r.Nanite.MaxPixelsPerEdge` 2 and 4,
  `r.SkeletalMeshLODBias 1`, `foliage.LODDistanceScale 0.5`, `grass.DensityScale 0.5`, `r.SSS.Quality 0`,
  `r.SubsurfaceScattering 0` (-0.24), `r.SeparateTranslucencyScreenPercentage 50`, `r.TranslucencyLightingVolumeDim 24`,
  `r.BloomQuality 1`, `r.LocalExposure 0` (-0.17), `r.Tonemapper.Sharpen 0`, `r.Shadow.RadiusThreshold 0.06`,
  `r.Shadow.DistanceScale 0.5`, `r.Shadow.MaxNumPointShadowCacheUpdatesPerFrame 1`, `r.Shadow.FilterMethod 1`,
  `r.Decal.FadeScreenSizeMult 4`, `r.Streaming.MipBias 1`, `r.MaxAnisotropy 4`, `r.RefractionQuality 0`,
  `r.SSR.Quality 0`, the Lumen scene and reflection knobs (`TranslucencyVolume.TraceFromVolume`, `.RadianceCache`,
  `LumenScene.DirectLighting.UpdateFactor`, `Radiosity.UpdateFactor`, `TraceDistanceScale`, `CardCaptureRefreshFraction`,
  `NumProbesToTraceBudget`, `Temporal.MaxFramesAccumulated`, `Reflections.DownsampleFactor 3`,
  `MaxRoughnessToTrace 0.2`, `Reflections.ScreenTraces 0`), `r.VolumetricFog.HistoryMissSupersampleCount 1`,
  `InjectShadowedLightsSeparately 0`. The note adds hair strands, particles and the DLSS presets 3 and 6 against 5.
- The fog's other knobs: `LightFunction 0`, `TemporalReprojection 0`, `HistoryWeight 0.95`,
  `UpsampleJitterMultiplier 1`, `r.Tonemapper.GrainQuantization 0`, `r.FilmGrain 1`: 0 `[measured 2026-12-04]`.
- The fog's THICKNESS: not measured, the rows are void (the game puts the value back within 0.7 s); by the engine's
  design a thinner fog is the same work `[inferred-static]` (note `2026-12-04-the-fog-lines`).
- The bounce light's fine settings, three times over: 2026-11-10 (within 0.2 ms: refresh rates, light format, far
  probes, smoothing, bent normal), 2026-12-06 (13 switches, all within 0.2 ms), 2026-12-10 (20 switches, within
  0.3 ms, the second work queue too). "A fixed block." The board: "Do not sweep it again."
- At the car park on the real headset, under 0.1 ms each `[measured 2026-12-26, n=1]`: grass and foliage off, clouds
  off, reflections off, see-through surfaces at half size, Nanite coarser, contact shadows, bloom (-0.15), shadow
  quality 2, shadow size 512, shadow distance 0.85, bounce rays 6, probes 64, far-probe budget 100, reach half.
- Fixed foveation (`vr.VRS.HMDFixedFoveationLevel` 2, 3, 4): no change, three times (2026-11-10, 11-13, 12-10).
- `vr.HiddenAreaMask`: does nothing under the injector `[measured 2026-11-10]`.
- `VR_AFW_UltraResponsive` off, `VR_SynchronizationMode` 1 for 2, `r.RayTracing.Culling.Radius 3000`,
  `r.RayTracing.AsyncBuild`: nothing `[measured 2026-11-13, real headset]`.
- Threading settings: `r.RDG.ParallelExecute 0` (+0.25), `r.RHICmdWidth 2` (+0.10),
  `r.RHICmdMinDrawsPerParallelCmdList 1024` (-0.30), `r.RHICmdBypass 1` (-0.07) `[measured 2026-12-10, n=1 each]`.
- `r.GPUScene.ParallelUpdate 1`, `r.LumenScene.ParallelUpdate 1`, `d3d12.FastAllocator.MinPagesToRetain 24`: nothing,
  both headsets `[measured 2026-12-26]`.
- The shared blocking map (b064): works, costs the same `[measured 2026-12-09]`.
- `r.Shadow.DistanceScale 1` against 0.85: 0.00; `r.Shadow.RadiusThreshold 0.04` against 0.1: 0.07 ms at the town start
  `[measured 2026-12-11, n=1]`.
- Virtual Desktop's Snapdragon upscaling: "no cost to the game" `[reported, not measured]`.

### 2b. Slower, or broke the picture, or crashed (do not repeat)

- **Crash at once:** `r.Lumen.ScreenProbeGather 0` and `r.Lumen.IrradianceFieldGather 1` `[n=1 each, 2026-12-04]`
  (note `2026-12-03c`).
- **Slower:** `r.Lumen.Reflections.ScreenTraces 0` with ray tracing on: +1.07 ms;
  `...HierarchicalScreenTraces.MaxIterations 50->20`: +0.67 (2026-11-13, real).
  `r.LumenScene.Radiosity 0`: +1.1 ms at the car park; `r.Lumen.ScreenProbeGather.IntegrationTileClassification 0`:
  19.7 ms on the way back (2026-12-26, real). `r.LumenScene.SurfaceCache.AtlasSize 1024`: +1.03 (2026-12-06).
  Fixed foveation forced on by the byte patch: +0.13 to +0.17 ms (2026-12-10, closed, SH2-047). A test box per decal:
  +0.45 ms (2026-12-10, `[disproved]`). The worker way outdoors and on the real headset: +0.4 to +0.76 ms (stays
  off; SH2-049 closed on Tefa's word 2026-12-26). The three streaming limits down (1 / 1.5 / 1.5): five times the long
  frames on the pretend headset (2026-12-26).
- **Broke the picture, struck off by Tefa:** `r.VolumetricFog.GridPixelSize 12` (the fog swims with the head, lines
  very noticeable); `r.Lumen.Reflections.Allow 0` (the whole wet road changes with the head's tilt)
  `[disproved as a saving, 2026-12-04]`. `r.ContactShadows 0` + `r.AmbientOcclusionLevels 0` (buildings "too
  bright, like they are missing some layer", 2026-12-05). Bounce light off outdoors (no fog, the world bright,
  2026-12-05; the main menu too bright, 2026-12-03). `r.AOGlobalDistanceField 0` outdoors (removes the town's dense
  fog; out of the build since b039, 2026-11-22). `r.Lumen.Reflections.Temporal.MaxFramesAccumulated 32->4` (a grainy
  sparkle, 2026-12-17). `r.EyeAdaptationQuality 0` (the picture 121 times its noise, for nothing).
  `r.Lumen.ScreenProbeGather.GatherOctahedronResolutionScale 2` (3.4 times brighter).
  `r.SSR.Quality 0` (one eye's glass pane far darker than the other, 2026-12-22; not for the build yet, SH2-156).
  Shadows on the nearest N lamps only (lamps light through walls; Tefa: "will break immersion", dropped 2026-12-10).
  `r.RDG.TransientAllocator 0` (2 crashes in 6 starts).
- **Traps for any timing run** (each has spoiled readings before): the PRESS ANY BUTTON TO PLAY screen (the world is
  drawn behind it and the numbers react); the "controller disconnected" box (holds the game at a flat cap); a pause
  nobody noticed; the base drifting by 1 to 4 ms inside a session when another program loads the PC; a live change of
  `r.ScreenPercentage` rebuilds DLSS every time (dossier 16) and throws green speckles into the flat window; a frame
  capture (PIX attach refused, Nsight hung the game twice: dossier 26 "Dead ends, do not repeat"); a reading with VR
  off ("headset off" in the heartbeat: the flat game).

## 3. Tefa's standing decisions about picture quality

| Decision | His words or the gist | Date | Source |
| --- | --- | --- | --- |
| Max settings, the look untouched; the fog dense and right; invisible savings first | "get the game running as well as possible with max settings ... without sacrificing how the game looks. fog is important to look dense and right" | 2026-11-10 | note `2026-11-10`; memory "SH2: max settings, no visible loss" |
| DLSS on only | "i think we need to develop this mod with DLSS on only" | 2026-11-12 | memory "SH2: DLSS on only" |
| No pop-in; a shorter draw distance only if nothing visibly pops | "not draw distance, i hate when things are popping in and out of existence"; "i only hate the pop in" | 2026-11-13 | note `2026-11-13c` section 7; the same memory note |
| Ray tracing off for good | "ray tracing off for good yes, we build it around rt off"; "RT is too costly to run in VR that's a fact" | 2026-11-22 | note `2026-11-22-start-crash-is-not-window-view`; memory "SH2: ray tracing off for good" |
| The frame warp parked (kept in the build, off) | "we have to drop the AFW for now" | 2026-12-03 | note `2026-12-03c` |
| DLSS Balanced is the floor | "i really don't want to go lower than balanced dlss, it really is noticable" | 2026-12-03 | same; memory "SH2: DLSS Balanced is the floor" |
| The flashlight's shadows off; its brightness at 25 % | "i want these shadows kept off please"; "25% is the one, keep it" | 2026-12-03 | note `2026-12-03c` |
| The fog's cells across the view stay at 8 (12 struck off; 10 never worn) | "the fog is moving with my head movement ... lines in the fog are very noticable"; at 8: "fog stays still now" | 2026-12-04 | note `2026-12-03c`, "00:30 to 01:20" |
| Lumen reflections stay on | "it's better, before it was the whole road that changed" | 2026-12-04, 12-05 | same; note `2026-12-05c` |
| The corner shading (contact shadows, ambient occlusion) ON for good | "yeah that has to stay on" | 2026-12-05 | note `2026-12-05c` |
| The bounce light is kept outdoors | "without the bounce light there is no fog and the world is bright and looks off" | 2026-12-05 | same |
| The bounce light on everywhere (in the build as BOUNCE_MODE 0 since b063) | "i want the bounce light on everywhere, for the game to look the same across the board" | 2026-12-06 | note `2026-12-06`; note `2026-12-09` |
| The fog's slices in depth at 96 (worn: "feels smoother, fog looks the same, maybe lines a bit more noticable"; 29 gave nothing, back to 96 on his word) | as quoted | 2026-12-05 | note `2026-12-05c` |
| Native stereo fix starts OFF | "switch off the native stereo fix to start automatically" | 2026-12-05 | same (b061) |
| Virtual Desktop on Medium is acceptable | "i tried it on medium too, and that works great, just needs that little more push to be a consistent 72fps"; High: "the sharpness with High is ok"; he dislikes SSW: "i don't like these warp things at all" | 2026-12-05, 12-11 | notes `2026-12-05c`, `2026-12-11` section 6 |
| Shadows that appear as he walks closer: refused | "can't use it, will break immersion" | 2026-12-10 | note `2026-12-10f` |
| Shadows from moving things under fixed lamps (b079, off in the build's level 2): NOT settled | "James or the enemies don't have shadows at all, but strangely it is not the worst ... another time, let's measure the impact of that" (SH2-048: the look and the saving worn are still owed) | 2026-12-17 | note `2026-12-17-the-double-picture`, section 3 |
| View distance 2 (higher than the game's 1) | "draw distance needs to be higher"; at 2: "draw distance better thanks" | 2026-12-11 | note `2026-12-11` section 6 (SH2-064) |
| Simple reflections by default (`r.Lumen.Reflections.ScreenTraces 0`) | "yes, simple reflections now and keep hunting the real fault" | 2026-12-18 | note `2026-12-18d` section 2 |
| Reflections' roughness cut at 0.25 | "good" | 2026-12-21 | the comment in `dev-archive/native/src/tuning.cpp` |
| Motion blur off (the general rule: every screen effect off in VR) | set in the menu | 2026-11-13 | note `2026-11-13c` section 8 |
| The eyes must agree | "the eye fix really does need to be instant"; a shadow on held things only when both eyes agree (F-344) | 2026-12-05, 12-10 | note `2026-12-05c`; the board, SH2-060 |

## 4. Gaps: what no earlier measurement covers

1. **No single table at today's setup.** Every big number above was taken under a different setup. The only
   real-headset set at the current one (b199, Medium-size 2112 x 2304, DLSS Balanced, ray tracing off, warp off,
   bounce on) is 2026-12-26 section 9: n=1 each, standing still, three outdoor places.
2. **Most real-headset savings are cut off by the 13.9 ms cap** (every ⚠️CAP row). The true sizes of the bounce light,
   the fog and the fog grid at the town start and Martin street are not known. The car park is the one place with
   room to read them.
3. **The real headset indoors now.** The armory was last timed on the real headset on 2026-11-22 (warp on) and
   2026-12-03 (worn, n=1). "The RHI thread limits the armory" is a pretend-headset result; on the real headset "no
   processor thread is the limit anywhere" was read at four places that do not include the armory.
4. **The build's own savings were never timed on the real headset:** b079's less-to-draw rows, the decal mask step
   (the note itself asks for "one worn check"), `decalhide`, simple reflections against full ones with ray tracing
   off, `MaxRoughnessToTrace 0.25`, `SmoothBias`, `r.Lumen.Reflections.DownsampleFactor 2` with ray tracing off.
5. **Never measured at all:** the native stereo fix's cost; DLSS itself (level by level, and its preset) on the real
   headset without the warp; texture detail and texture memory (`r.Streaming.PoolSize`; SH2-157 read only who sets
   it); hair; anisotropy on the real headset; the game's own menu settings one by one (`Adv_*`: Shadows, SSR and the
   rest), which is what a player would change; Virtual Desktop's encoder load and bitrate; the headset picture size as
   a clean A/B at one spot (2026-12-05's three presets were "not the same spot to the metre", one start each);
   Cheeky Foveated DLSS (SH2-074, never run).
6. **A list of one frame's passes with times** (which pass costs what on the card): never got. Every "cost" above is
   an on/off difference, so overlapping parts do not add up, and the roughly 8.7 ms "left with everything off"
   (2026-11-10, pretend) was never split.
7. **Moving.** Almost every row is standing still. The surface cache's refresh while moving, the first-visit cost on
   the real headset in a town street, and the garbage-collection passes are not measured.
8. **Places.** Nothing past the first streets: the apartments, the hospital, the otherworld, the woods path and the
   long road after the car park, a room with an enemy, a fight.
9. **The 2026-12-26 base drift** (the car park 15.2 ms for half an hour, then 15.9 to 16.0; the PC "about 1.5 ms
   slower before 12:46") has no known cause.
10. Two sources I could not check: The Optimizer's real-headset tour of 2026-11-22 (the "67 -> 72" for ray-traced
    reflections is quoted from a memory note, the tour's own file is in another repo and was not read), and the
    board's "+2.1 ms" for ray tracing on b013 gives no base frame time.
