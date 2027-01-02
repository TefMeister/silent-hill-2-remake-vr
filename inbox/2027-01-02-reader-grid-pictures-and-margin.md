# 2027-01-02 reader: where the mist light grid keeps SHLighting0/1, and what is known about a hidden margin

From: the background reader of the 2027-01-02 live session (row SH2-082, fault F-833). No game touched, nothing built, nothing run
except `recon/2026-12-31-bounce-light/fn.py` on single functions (under half a second each). For: the modding lane (a possible b272).

## 1. The grid's four pictures (function exe + 0x3589F70; rbp = rsp + 0x100, r15 = the builder, r14 = the view)

Read with `fn.py 143589F70` (the whole function, 0x143589F70 to 0x14358BB4A), `fn.py 143594140` and the lines round 0x143971E55 of
`fn.py 1439709D0`. Every address below was read in that output. `[inferred-static 2027-01-02]`

| picture | made at | kept at | its write handle kept at |
| --- | --- | --- | --- |
| `SHLighting0` | + 0x358B016 | **`[rbp + 0x198]`** (written + 0x358B01E; = `[rsp + 0x298]`) | `[rbp + 0x170]` (+ 0x358B080) |
| `SHLighting1` | + 0x358B039 | **`[rbp + 0x190]`** (written + 0x358B04F; = `[rsp + 0x290]`) | `[rbp + 0x178]` (+ 0x358B09E) |
| `SHLightingNewHistory0` (first) | + 0x358B0B3 | `[rsp + 0x68]` (+ 0x358B0BB) | `[rbp + 0x180]` (+ 0x358B119) |
| `SHLightingNewHistory0` (second) | + 0x358B0D4 | `[rsp + 0x60]` (+ 0x358B0EA) | `[rbp - 0x40]` (+ 0x358B13C) |

- The two slots `[rbp + 0x198]` and `[rbp + 0x190]` are written once each and read once each (+ 0x358BA86, + 0x358BA9A) in the whole
  function; nothing else touches them. rbx and r12 also hold the two pictures for a few instructions after their making and are then
  reused (r12 at + 0x358B0EF, rbx at + 0x358B0B8): NOT usable at the pass. `[rbp - 0x40]` is reused at + 0x358B803 (the pass name).
- **All four write handles go into ONE pass's parameter block**: + 0x358B229 to + 0x358B250 copy `[rbp+0x170]`, `[rbp+0x178]`,
  `[rbp+0x180]`, `[rbp-0x40]` to the block's + 0x10, + 0x18, + 0x20, + 0x28 (r12 = block + 0x10). That block is the one handed over
  with the pass `Integrate %ux%ux%u` at **+ 0x358B9B6** (the call to exe + 0x4006000, the spot b271's GRID stand-in already sits on).
  No other pass is added between the makings and that call, and no jump between + 0x358B016 and + 0x358B9B6 leaves that range.
  So `Integrate` is the first, the only and the last pass of this function that writes `SHLighting0/1`: **a fill added at b271's
  existing grid spot is already after their last write.** At that spot the stub's rbp is the function's rbp, so the two pictures
  are `[rbp + 0x198]` and `[rbp + 0x190]` beside the pair it reads now (`[rbp - 0x98]` = `[rsp + 0x68]`, `[rbp - 0xA0]` = `[rsp + 0x60]`).
- After the pass the function publishes all four in the VIEW: + 0x358BA90 `[view + 0xB490]` = SHLighting0, + 0x358BAA4
  `[view + 0xB498]` = SHLighting1, + 0x358BAB6 `[view + 0xB4A0]` = NewHistory (first), + 0x358BABD `[view + 0xB4A8]` = NewHistory
  (second); then three doubles at + 0xB4B0.., a shift at + 0xB4C8, three sizes at + 0xB4CC... (+ 0x358B9F0 to + 0x358BA6E before
  that: the two NewHistory pictures made the grid's memory at `[state + 0x1338]` / `[state + 0x1340]`, state = `[view + 0x2488]`,
  skipped when there is no state or `[view + 0xA490]` bit 0 is set.)
- **What the fog is handed**: the fog function's call at + 0x3971E55 goes to exe + 0x3594140 with r8 = view + 0xB2D0 and
  r9 = view + 0xB4E0. That small function copies `[r8 + 0x1C0]`, `+ 0x1C8`, `+ 0x1D0`, `+ 0x1D8` (= view + 0xB490, B498, B4A0, B4A8:
  exactly the four above) into its result at + 0x1E0, + 0x1E8, + 0x1F0, + 0x1F8 (+ 0x359431B to + 0x3594370), a stand-in picture
  (`[r15 + 0x58]`) where one is missing. **So the fog's lighting is handed ALL FOUR pictures of THIS frame's grid**; this confirms
  the note's `[hypothesis]` that the call at + 0x3971E55 is where the fog gets the grid. Which of the four its shader samples is
  in the shader: still not readable from the program file.
- `[hypothesis]` from memory of Epic's public engine source, NOT read in this game: the four are the engine's
  `LumenTranslucencyGIVolume` Texture0/1 and HistoryTexture0/1, and the stock fog shader asks for the time-filtered pair (the
  NewHistory two). If this game kept that, "grid 1" of b271 already fills what the fog reads, and filling SHLighting0/1 too would
  change nothing for the fog (it would for other see-through things). The proof run's step 4 decides, not this.

## 2. The hidden margin: what exists, collected (no design)

**In the mod's source (`dev-archive/native/src`)**
- `realcam.cpp` / `realcam.h` (143 + 18 lines): the ONLY place the mod writes an eye's projection. It swaps one entry of the stereo
  device's function table (`CalculateStereoProjectionMatrix`, entry 12 by the injector's log line, refused unless table and log
  agree; `install()` lines 84 to 101), calls the old entry first, then overwrites `out[0]`, `out[5]` (the two scale numbers) and
  `out[8]`, `out[9]` (the off-centre) (`hooked()` lines 62 to 79). Today only while the cutscene flat screen is on (`g_active`),
  and it forces a CENTRED picture. Its header says which step runs last: the engine uses what comes back as it is, the injector's
  own hook is inside the function called first. Fed from `plugin.cpp` line 205 (`realcam::on_pre_view`, only `if (is_double)`)
  and 206; switched by `cutscreen.cpp` lines 76 / 78. `[inferred-static]`; worked live 2026-11-12 (note 2026-11-12c lines 40 to 49:
  "the projection's first number 1.000 -> 3.943") `[reported]`.
- Readers of the eye's projection, which take it from the view itself and so would follow a changed one: `viewshape.h`
  (`is_projection`, line 10), `wirepaint.cpp` (393 to 460; line 460 turns `p00` into a ray pixel's angle), `stripfill.cpp` (78 to 95)
  with `stripfill_math.h` (line 6: clip x = x * p00 + z * p20 ...), `ownmask.cpp` (lines 25 and 39), `reflprobe_math.h` (line 13).
  Note 2027-01-02c: the projection was found at view + 0xF0 in 40 runs and + 0x90 in 11. `[inferred-static]` / `[reported]`
- Picture SIZE: nothing in the mod sets the eye's size. `devcvars.cpp` (line 29) holds `r.ScreenPercentage` (the inner, pre-DLSS
  size) from `sh2vr_devcvars.txt`. The outer size is the injector's `OpenXR_ResolutionScale` in its config.txt: takes only at a
  start, cannot be set through the plugin interface (note 2026-12-27 section 11; note 2026-12-04 line 97) `[reported, measured]`.
- `deband.cpp` (lines 159, 414) works on "the left, eye-sized part" of the scene target right before the copy to the headset: the
  last place of ours that touches the finished picture. `[inferred-static]`

**Where the eye's projection and size are set (the injector, from our own readings of its source)** `[reported]`
- `engine-research/readers/2026-11-12-mod-uevr-2d-mode-source-reading.md` lines 38 to 42 and 120 to 128: the injector hooks the
  engine's projection function inline (`FFSR:1050`), writes `m[0][0]`, `m[1][1]` at `FFSR:5246-5258`; picture size from
  `get_hmd_width/height` (`VR.cpp:2840-2870`); `adjust_view_rect` makes the double-wide target (`FFSR:4763-4777`).
- `engine-research/ENGINE-DOSSIER.md` lines 1673 to 1677: any change of the eye size re-makes the view and depth targets, every
  OpenXR swapchain and the DLSS feature. Lines 1048 to 1104: the frame-warp path's `Crop` of the drawn eye, a 1:1 copy.
- NOT in any note I found: where the injector tells the headset which field of view the handed-over picture covers. That decides
  whether a wider-drawn picture would be shown stretched, and it is not read yet.

**What notes say was tried or measured about a margin: nothing was tried.**
- Note 2027-01-02b section 9 (lines 184 to 186): "a view drawn a little WIDER than what is shown (a hidden margin of one frame's
  turn) ... costs drawing time in proportion to the margin; not built, not costed. Last step in the chain would be the crop, which
  is ours." Section 10.2 (line 227): Tefa wants it on all four sides, "even just a little will help, especially with ofxr".
- Note 2026-12-28 (OFXR worn) line 9: for the quick head turn, "Untried: 90 Hz; a wider picture than the view."
- Sizes to hold a margin against, from 2027-01-02c section 4: at 300 degrees a second and 36 drawn frames one frame's turn is 8.3
  degrees (10 to 30 of 223 fog columns); a grid cell is about 3.6 degrees.
- Cost figures that exist are for the picture's SIZE, not for a margin: pretend headset 2044 x 2249 an eye, the car park 14.0 to
  15.2 ms (note 2026-12-27 section 11); 2048 x 2240, the prison gun room, 19.4 ms at the Ultra load against 16.4 at the Medium
  load (note 2026-12-03c). No dead end is recorded for the margin itself.
- A related dead end, for the opposite direction: "Not an option: cropping the 90-degree picture" for cutscenes, too few pixels
  left (the 2026-11-12 reader, line 154).
