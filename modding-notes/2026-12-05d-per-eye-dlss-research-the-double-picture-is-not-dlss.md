# 2026-12-05 evening: per-eye DLSS research. Each eye already has its own DLSS; the double picture is NOT DLSS (hand-on, Opus, simulator then the real headset with Tefa)

Job (Tefa, ~16:45): cure the double picture (SH2-017 / SH2-042) without the native stereo fix's second full render,
"giving each eye its own upscaler run while still drawing the world once". Build **b062** = b061 + a DLSS probe
(`dev-archive/native/src/dlssprobe.cpp`), off unless the profile has `sh2vr_dlssprobe.txt`. Installed (probe file
removed again at the end, so it behaves as b061).

## 1. How the game calls DLSS (static, public NVIDIA DLSS SDK headers + the game exe)

- The game uses NVIDIA's DLSS UE plugin directly (`SHProto/Plugins/DLSS`, `nvngx_dlss.dll`); Streamline is there only for
  frame generation. The NGX library is linked into the exe (it exports `NVSDK_NGX_D3D12_*`) and looks up the driver core's
  (`_nvngx.dll`) Create/Evaluate/ReleaseFeature once, keeping the addresses in its own data `[inferred-static]`. The probe
  stands in those three words (found in the exe's writable sections, one hit each `[verified-live]`) and passes every call
  on unchanged, through the injector's own hooks on the core.
- DLSS can evaluate a sub-rectangle of a larger picture. Exact public names `[read in NVIDIA/DLSS include/nvsdk_ngx_defs.h]`:
  create `DLSS.Enable.Output.Subrects`; evaluate `DLSS.Input.Color.Subrect.Base.X/Y`, `DLSS.Input.Depth.Subrect.Base.X/Y`,
  `DLSS.Input.MV.Subrect.Base.X/Y`, `DLSS.Input.Translucency.Subrect.Base.X/Y`, `DLSS.Input.Bias.Current.Color.Subrect.Base.X/Y`,
  `DLSS.Output.Subrect.Base.X/Y`, `DLSS.Render.Subrect.Dimensions.Width/Height`, `Reset`, `Jitter.Offset.X/Y`, `MV.Scale.X/Y`.

## 2. What the probe saw `[measured 2026-12-05]`

Stereo fix OFF (simulator 2048 x 2194 per eye, and the real Quest 3 on Virtual Desktop Godlike 90 Hz, 3072 x 3264 per eye; DLSS Balanced, 58 %):
- **Two DLSS features, one per eye, two evaluates a frame**, each with its own handle = its own history. Created as a pair
  at every start and at every size change (the old UEVR logs show the same pairs since 2026-11-12). The "one shared
  history" idea is disproved.
- Create: in 1188 x 1273 (Godlike 1782 x 1894), out 2048 x 2194 (3072 x 3264), quality 1, flags 73 = HDR + inverted depth
  + auto exposure (motion vectors at display size, `MVLowRes` off), output subrects enabled.
- Colour and depth: the double-wide inner picture (2376 x 1276; Godlike 3568 x 1896), left eye base 0, right eye base
  1188 (Godlike 1784). Motion vectors: a separate full-size texture per eye (2048 x 2194), base 0. Output: its own texture
  per eye, 2376 x 2196 (Godlike 3568 x 3264), written at 0,0 (the texture is wider than the eye: 2048 / 2376 = 0.862).
- Jitter: on the simulator the right eye's jitter was the left eye's of the frame before; on the real headset both eyes
  had the same jitter each frame. MV scale 1, reset only on the first frame.
- At 100 % (simulator): DLSS still runs (DLAA, 2048 in, 2048 out), the output texture 4096 wide.

Stereo fix ON (live, simulator): still two handles; each eye now has its own single-eye picture (colour 1188 x 1276, output
2048 x 2196, no spare width), the two eyes' jitters run in their own phases.

## 3. The double picture on the real headset (Tefa wearing, Godlike, main menu restroom, leaning back and left)

Seen straight after every start (3 of 3 starts). One change at a time, his word after each `[verified-live 2026-12-05, n=1 each]`:

| change (live) | double picture |
| --- | --- |
| motion vectors at render size (`r.NGX.DLSS.DilateMotionVectors 0`) | still there |
| **DLSS OFF at the same 58 % (`r.NGX.DLSS.Enable 0`; the engine's own upscaler)** | **still there** (start 2), and again in start 3 |
| 75 %, DLSS off | start 2: gone. Start 3: still there |
| 66 %, then 58 % DLSS off, then DLSS on 58 % | gone, could not make it come back (start 2) |
| 59 % and back (start 3) | still there |
| 75 % with DLSS on (start 3) | still there |
| `r.TemporalAASamples 1` with DLSS off at 75 % (start 3) | faded out by itself about 10 s later |
| the injector's ghosting fix off and on (after it had gone) | did not bring it back |
| the restroom's fake mirror removed before looking (start 4) | still there |
| DLSS off + 75 % + TemporalAASamples 1 (start 4, 4 min in) | still there, "different now, like seeing stuff from a different angle" |

So:
- **It is not DLSS** `[verified-live, 2 starts]`. The 2026-11-12 "DLSS off: gone" ran at `r.ScreenPercentage 100` too
  (the devcvars file then held both), so that was the 100 % cure, not DLSS off. The per-eye DLSS design (step 4 of the
  job) is dropped: DLSS already runs per eye.
- It is a STATE that comes with the start and sometimes clears by itself (twice, 4-5 min into a run, each time a few
  seconds after some unrelated change); not a steady result of any one setting tried. The 2026-12-04 cures (100 %, the
  stereo fix) were single live looks and may have met the same clearing `[hypothesis]`.
- The game's fake mirror over the sinks (`FakeToiletMirror_B_C_0`, component `SHFakeMirrorComponent`, a scene capture into
  `/Game/Game/FX/FakeMirror/FakeMirrorRT`, captured by the game's own code: `bCaptureEveryFrame` false, `Deactivate` and tick
  off did not stop it) is NOT the cause. Separate fault, for the board: **in the left eye that mirror shows a picture that
  moves with the head; in the right eye it looks normal** (Tefa). Its capture is driven by the game from the camera; in VR it
  follows one eye `[hypothesis]`. With its target taken away the engine draws the "missing texture" pink there (Tefa's
  picture 17:48): that pink was ours, not the game's.
- The injector in the folder `UEVR-nightly-AFW-beta.5` reports `Tag: UEVR_AFW_v1.0-beta.4` in every run today; the same copy
  as all recent runs.

## 4. Leads left (for Fable: a failure with no obvious cause)

1. Something with a long memory that starts wrong: Lumen's radiance cache / screen probes, the volumetric fog's history,
   the distance fields (the 2026-12-05 "two stale light stores" finding: `r.AOGlobalDistanceFieldForceFullUpdate 1` then
   `r.Lumen.RadianceCache.ForceFullUpdate 1` level the eyes' light). Test: at the start, with it showing, those two
   refreshes one at a time. lightfresh.cpp (b059) refreshes only after loads, jumps and world parts loading: in the
   main menu it NEVER ran in any of today's runs (no `lightfresh:` line in the kept logs) `[measured]`. Cheapest next test.
2. Which eye: still not asked with one eye closed. Ask first next time.
3. A recording of the eye pictures at the moment (OBS window capture of the injector's mirror does not show it; the
   simulator never shows it at 2048 per eye): a plugin-side dump of one eye's final picture would let Claude see it.

Logs (profile `logs-kept/`): `2026-12-05-1656-dlss-probe-sim.txt`, `-1712-dlss-probe-godlike-1.txt`,
`-1716-dlss-probe-godlike-2.txt`, `-1725-godlike-3-mirror.txt`, `-1742-godlike-4-mirror-off.txt`.
