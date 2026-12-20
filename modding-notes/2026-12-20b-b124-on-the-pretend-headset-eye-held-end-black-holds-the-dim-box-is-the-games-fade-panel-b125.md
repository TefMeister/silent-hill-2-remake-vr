# 2026-12-20b: b124 on the pretend headset: the eye held, the end's black holds; the dim box is the game's HUD fade panel (b125); a flat-shot frame left; the shadow lead

[ID SH2-081], [ID SH2-078], [ID SH2-083], [ID SH2-084]. After note 2026-12-20. /lm, Opus, 02:20 to 03:0x, the PRETEND
headset (OpenXR Simulator) as a one-off on Tefa's word ("yes please"; the real-headset rule for this game stands).
Pictures, recorder and logs: `dev-archive/recon/2026-12-20b-b124-pretend/` (`watch124.py`, run1 = b124, run2 = b124
with the fade panel collapsed by hand, run3 = b125). Saves put back by hash after each run.

## 1. The start: the eye held [SH2-081] `[verified-live 2026-12-20, pretend headset, n=3]`

The town-start street cutscene (`town-start-big-map`, James placed at (-2768, 41500), walked south: on this save
the pad stick's LEFT walks south, -y). Three runs alike:
- `the eye held where the player last saw from (kept)`; PROOF at 0.1 and 0.4 s: the view held by James, the camera
  manager 0 cm from the pin, **"the eye held: yes, it would have jumped 714 / 715 / 715 cm without the hold"** (the
  cutscene moves James 7.3 m; the expectation "over 100" met).
- One re-take 0.03-0.04 s after the cut, as in b123. World on again at 0.80 s, the arm offset read back right.
- Simulator pictures (`run1/fz-0-sim.png`, `fz-1-sim.png`): the frozen street head straight, then the head 46 degrees
  left = the street turned with it. **No hands in either frozen picture.**
- Not got: the mod's own eye pictures just before the cut (the recorder's eye-picture loop saved none in run1; its
  wait was too short; widened for run2/3, not checked). The headset's own picture = the simulator's picture here.

## 2. The end: black holds, no dip [SH2-078] `[verified-live 2026-12-20, pretend headset, n=3]`

Simulator pictures back to back (every 0.35 s) from the end's "black now" to 3.5 s after the fade-in
(`runN/end-bright.txt`): black (0.3-0.4) until "the switch is done, fading back in", up over 0.4 s to the play
view, then steady (105-106) to the end. **No play view between the black and the fade-in, no dip after it**
(Tefa's b123 dip: 1.45 s of play view, then down to 6). Before the game's stop (the hold's first 1.4 s) the pictures
read 16: the flat cutscene screen, emptied to grey, seen at the side.

**Left [SH2-078]:** run3 `end-04` (1.79 s after "black now", 0.4 s after the game's stop, the flat screen going off):
**the cutscene's flat last shot (James from behind) on the head-following panel, left eye only, one picture**. This is
Tefa's "two frames of the cutscene's flat last shot" (clip "cutscene end 1", frames 42-43). In run1 the same moment
showed a blank grey panel. So when the flat screen goes off, UEVR's panel shows a stale 2D picture for a frame or
two `[measured, n=1 with a picture]`. Not fixed. Ways: keep the panel hidden (or black) for a few frames around the
switch off; or turn the 2D screen off only after the game's picture is black on it.

## 3. The dim box is the game's HUD fade panel [SH2-083] `[measured 2026-12-20, n=1 each way]`

- run1 (b124): `end-05` and `end-06` (2.1 and 2.4 s after "black now") = **a grey, then a dark grey, rectangle in the
  middle of the view with James's subtitle on it**: Tefa's dim box, on the pretend headset too.
- The viewport's widgets listed: the only full-screen dark sheet is **`GameplayFade_WidgetBP_C`**
  (`/Game/Game/UI/GameplayHUD/Fade/GameplayFade_WidgetBP`, native `SHGameplayFadeWidget`, a child of
  `GameplayHud_Widget_C`, default fade 2 s). Read through the end: opacity 1, colour 0.19 0.20 0.20.
  UEVR draws every widget on its menu plane, so the game's own fade-in sheet is a floating box in VR.
- run2 (b124, the panel collapsed by hand at "black now"): **pure black (0.3) until our fade-in, no box**.
- **b125 (`fadepanel.cpp`)**: every instance kept collapsed in play, as `crosshair.cpp` does (found once a second,
  re-collapsed in the post-engine tick from the visibility byte). `sh2vr_fadepanel_keep.txt` in the profile leaves
  it alone (to compare). run3 on b125: no box, `shown again by the game: 0`.
- Not known: whether the game uses that panel for anything a VR player needs (a death or load fade). In VR it can
  only ever show as a box, and our camera fades darken the world; Tefa's eyes will say.

## 4. James's shadow [SH2-084]: the lead, not tested `[measured: the channel; hypothesis: the cause]`

The reader (static) and the log agree: the shadow body (`shadows.cpp`, a hidden copy casting a hidden shadow) is on
**lighting channel 1 only** ("channels 010", log), since b040 (`settings.h` `SHADOWS_COPY_ON_TORCH=false`); the IK arm
mesh is on channel 0 (the default, `ik.cpp`, `[inferred-static]`). A light lights and shadows a part only if their
channels overlap: **a window light on channel 0 only shadows the arms and not the body**, the armory lamp must carry
channel 1. Ruled out (the arms would go too): shadows off on the light, a static light. Test (the first-enemy room,
not reached tonight; the town street is overcast, no shadow to judge): read the window light's `LightingChannels`
against the armory lamp's; then `SetLightingChannels(true,true,false)` on the copy and a floor picture. Likely fix:
the copy back on channel 0 (b040 took it off for the torch's hair shadows; since b052 the torch's main light casts
none: check its second light and CloseLight first), then the armory frame time before and after. Detail: the
reader's write-up, kept as `dev-archive/recon/2026-12-20b-b124-pretend/reader-report.md`.

## 5. cutscreen.cpp split, move-only

Tag `pre-split-2026-12-20`. The reader's `split.py` (staging; every original line lands exactly once, only the two
anonymous-namespace wrapper lines dropped): `cutscreen.cpp` 394, `cutwatch.cpp` 129, `cutevents.cpp` 141,
`cutfreeze.cpp` 173, `cutscreen_internal.h` 61. Builds clean; run3 on b125 printed the same freeze, PROOF, end and
fade lines as b124 `[verified-live, n=1]`.

## 6. Left as found

b125 installed (plugin only; the scripts are b124's) and stamped; `sh2vr_cutlastframe.txt` still in the profile;
saves put back by hash; the game closed by its console quit.

## 7. Next

/ms, Tefa wears b125 on the real headset: two cutscenes' start and end (is the jump back gone, the hands gone at once,
the end black with no dip, the dim box gone?), and what is left of the flat-shot flash at the end. Then (/lm, real
headset): the end's stale-panel flash [SH2-078]; the shadow channels in the first-enemy room [SH2-084].
