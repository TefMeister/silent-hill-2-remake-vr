# 2026-12-19 (late), /lm (Opus): b122 live, the game takes the view back after the cut; b123 holds it every frame; the frozen street turns with the head; the shimmer, a first look

[ID SH2-081], [ID SH2-082]. After note 2026-12-19k. Pretend headset (OpenXR Simulator) throughout, `sh2vr_cutlastframe.txt`
empty in the profile (mode 1, the world paused). Installed at the end: **b123**. Evidence:
`dev-archive/recon/2026-12-19l-b122-lastframe/` (scripts, logs, pictures). Reader's review of b122:
`engine-research/readers/2026-12-19-reader-b122-cutfreeze.md`.

## 1. b122, the opening (New Game) `[verified-live 2026-12-19, n=1]`

All freeze lines came: pinned, world paused (made), 0.82 s, world on again (made), the view to the cutscene's camera,
then b120's way (flat screen on, 1.59 s, fade in, plays on); the end as before; no crash. **But the opening is no test of
this feature:** it starts straight from the loading screen, there is no gameplay before it (the pinned "last frame"
was a camera 9.5 m from James at yaw 0 pitch 0, not his view), and the mod's eye pictures showed the cutscene's sink shot.

## 2. b122, a walk-in cutscene: the street cutscene at the town start `[verified-live 2026-12-19, n=1]`

From `town-start-big-map`: the trigger is a line of three boxes across the street at y 40890
(`EastCity_GC20_TiggerCutscene_BP_C` 0/1/2 at x -4068, -2768, -1730; KNOWN.md's "(-2799, 40156)" is past it). James
placed at (-2768, 41500) by the connector and walked south on the pad stick sets it off (`Lv_EastCity_06_Logic`).
- Freeze lines as in section 1; **the cutscene moves James 7.3 m on the cut** (the pinned camera stays where it was).
- The mod's own eye pictures cannot see a freeze: its picture-taker waits on the game's tick, which stops in a paused
  world; every picture came after the freeze. The simulator's own capture (`simshot.py`) works paused (0.35-0.42 s each).

## 3. b123: the view checked every frame `[verified-live 2026-12-19, n=1]`

The reader's review found b122 guarded only the camera-cut handler, on the cut tick. b123 (`cutscreen.cpp`):
`freeze_hold()` every frame of the freeze (the view back to James if anything took it; a PROOF line at 0.1 and 0.4 s);
no freeze while a vault/squeeze/crawl plays; a freeze only from idle; the 3 s guard on the wall clock; an unpause the
game refuses is retried every frame for 5 s; the camera part's arm offset read back at the end.

Live, the same street cutscene:
- `0.04 s, the view had gone to SHCineCameraActor_...: back to James (made; re-take 1)`: **something after the
  camera-cut handler (the play handler or the sequence's camera track) hands the view to the cutscene's camera again.
  b122 would have shown the cutscene's first frame for the whole freeze.** After that one re-take, nothing took it.
- PROOF at 0.10 s and 0.41 s: the view held by James's pawn, the camera manager's view 0 cm from the pin.
- Arm offset read back right (0 cm), world on again (made), 0.81 s, then b120's way, plays on.
- Simulator pictures (`run4-sheet.png`): during the freeze the street is the last walking view; the head turned
  46 degrees left 0.4 s later shows the view turned with it (the pole and wires move across): **a frozen world to look
  around in**, as Tefa asked. Brightness 113 -> 92 at about 0.45 s: the fade is running.
- Seen, for Tefa's eyes: **the VR hands vanish during the freeze** (the pack's "paused" state, reader `[inferred]`:
  `ui_parameters.json` "paused"). The game's sounds stop for the 0.8 s `[inferred]`, not heard.

## 4. A cutscene from a button press: not reached

`east-city-window-vault` (the house window where Tefa's A press started a short cutscene four times, 2026-12-18): an
enemy on that street killed James 12 s after the load (the health watch said so at each hit); a second try, placed at
the window with the head turned toward it and A pressed, gave neither a vault nor a cutscene (the facing and spot need
to be exact). Left for Tefa's wear. The freeze hangs on the same camera cut whatever leads in `[inferred-static]`.
Saves put back after each run, checked by hash.

## 5. The shimmering lighting (SH2-082, Tefa mid-session): a first look, no answer `[measured, inconclusive]`

Tefa: "after ... the cutscene, look at the shimmering lighting ... you can clearly see it in the place where you tested
for messy double pic" (the restroom behind the main menu). On the pretend headset, 12 simulator pictures 0.4 s apart,
the head still, per-pixel spread (`shimmer.py`): the defaults alone gave 0.85, 1.21, 0.52, 0.41 (flickering pixels 0.9,
2.7, 0.1, 0.0 %) — the restroom's lamp changes strength in bursts and swamps any setting's effect. Bounce light off
0.43, `ScreenProbeGather.Temporal.MaxFramesAccumulated 32` 0.48, `DownsampleFactor 8` 1.45: all inside the spread.
The simulator's pictures (746 px an eye, 0.4 s apart) are too coarse and too slow to see a fine sparkle; the mod's own
eye pictures repeat one frame at the menu. **Needs Tefa's eyes:** is it a fine grainy sparkle (like the "glittery
sparkle on drain pipes" of 2026-12-17, which came with the reflections setting at 4, put back to 32 since), or light
that pulses? In the headset or on the desktop window? Then A/B worn, one setting at a time. Settings file put back
(compared byte for byte); its backup `sh2vr_devcvars.txt.bak-2026-12-19l-before-shimmer-ab`.

## 6. Left as found

b123 installed and recorded (`builds.py`, cutscenes/v0.1.0-b123). `sh2vr_cutlastframe.txt` (empty) left IN the profile:
without it b123 = b121's way. Saves put back. One start crashed at the main menu (the injector's known start crash,
`FFakeStereoRenderingHook` null read; the crash reporter closed, the next start clean). Game closed by its own quit
each time (the known crash on the way out).

## 7. Next

- /ms, Tefa wears b123 (SH2-081 and SH2-078 together): walk into the street cutscene from the town start, and a
  button-press one (the house window vault, `east-city-window-vault`): frozen world, look around, the fade, the hands
  gone for 0.8 s, sound; then the file out = b120's way to compare. And the shimmer: what it looks like, worn.
- The reader's smaller findings not yet done: log caps (40 lines) last the whole run; a BOM in the switch file turns 2
  into 1.
