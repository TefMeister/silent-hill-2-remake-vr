# 2026-12-20f (/lm, Opus, pretend headset + VR Bench): b128 unattended: the door push works, ray tracing off, the pack's stand-downs reach it

Recon: `dev-archive/recon/2026-12-20f-b128-unattended/` (the cutscene run `cut1/`, its console, the pad run). Helpers used:
`2026-12-09f-first-person/launch.py sim` + `inplay.py`, `2026-12-20d-b127-pad-door/sweep.py` and `force.py`,
`2026-12-20b-b124-pretend/watch124.py`. Saves swapped to `town-start-big-map` for the run and put back after.

## 1. The first log lines `[verified-live 2026-12-20, n=1 start]`
- `lua: main.lua sees PORTED.buttons=true doorpush=true os=table`: our stand-down flags DO reach main.lua's callbacks, and
  `os` exists. So the reload / buttons / fire / door push stand-downs work, and the pack's `os.clock()` lines are fine. The
  KNOWN.md / dossier 30 line "scripts do not share plain globals" is wrong for `SH2VR_PORTED` (it was the 2026-12-18 copy
  stopping early, the reader's section 2).
- `doorpush: the push is 6.00 + 0.030 per cm/s, at most 12.00`.
- **Ray tracing OFF on the first start after the file change:** `r.RayTracing`, `r.Lumen.HardwareRayTracing`,
  `r.Lumen.Reflections.HardwareRayTracing`, `r.LumenScene.Radiosity.HardwareRayTracing`,
  `r.Lumen.RadianceCache.HardwareRayTracing` all read 0 (connector). The "maybe one more start" for r.RayTracing was not
  needed: the game's settings had been written Off at the last exit by the pack itself.
- padhold's start line, camshake's play-camera line (before ON, after off) as on b126/b127.

## 2. The door push [SH2-085] `[verified-live 2026-12-20, pretend headset + VR Bench, n=1 each]`
The flower shop's double door, James at (3700, 49580, 107), turn 0; the robot's right hand swept 50 cm toward the door.
| sweep | right leaf | left leaf | doorpush line |
| --- | --- | --- | --- |
| 1.0 s, from closed | 0 -> 29.6 | 0 (untouched) | 8 ticks, force sum 65 |
| 2.0 s (slow), from 10 | 10 -> about 27, in several small touches as the leaf swings away | 0 | 4 + 1 + 1 + 1 ticks, 7 each after the first |
| 0.5 s (fast), from 10 | 10 -> 72 | 0 | 12 ticks, force sum 129 |
| 1.0 s at the LEFT leaf (James at 3800) | (bouncing shut by itself, see below) | 0 -> -87.6 (fully open) | 38 ticks, force sum -302 |
- **Only the touched leaf moves; slower hands nudge, faster hands throw it open.** The b127 failure (0 -> 0) is gone.
- **The right leaf is self-closing (the game's own door, not ours, not a link):** pushed by force alone (connector, no
  hand) to 88 it bounced off its stop and swung shut to 0 within 2.5 s; to 75 (8 x 20) it went back to 0 within 4 s;
  the left leaf never moved meanwhile. The left leaf, once at -87.6, stayed open. An earlier "the right leaf closed while
  the left was pushed" was this bounce, not a link between the leaves `[measured, n=2 force pushes]`.
- The force floor wobbles: 6 x 20 moved the closed right leaf 57 degrees last session and 0 tonight (n=1 each); 8 x 20
  moved it. The hand's push starts at 6 a tick and rises with speed, so a normal push clears it, but a very slow push
  against a closed leaf may do nothing. Tune with `sh2vr_doorpush.txt` after Tefa's wear.
- The double-door row (FLAT, "pushing one leaf opens the other", b044) is not reproduced by our push: it moves one leaf.

## 3. The cutscene's end: the flat-shot flash [SH2-078] `[measured 2026-12-20, pretend headset + VR Bench, n=1 run]`
The town-start street cutscene (James at (-2768, 41500), walked south with VR Bench's LEFT stick x -1: the connector's
pad stick does NOT move James while VR Bench's input is on, it holds the sticks at 0), `watch124.py` -> `cut1/`.
- The start as on b124/b125: the eye held ("would have jumped" 7 m), the world paused 0.8 s, the switch in black.
- The end: `end-00..04` (0.3-1.7 s after "black now") brightness 16.4-16.8 = the emptied grey flat screen seen at the
  side, as in b125; **`end-04`, just after the flat screen went off, shows NO flat shot** (b125's run3 `end-04` showed
  James from behind on the head panel, brightness 40.2; side by side: `end04-b125-left-b128-right.png`); `end-05..08`
  pure black (0.3) until our fade-in, so the dim box (SH2-083) stays away too; fade-in at 1.50 s.
- **Not proof:** the pictures come every 0.35 s and the flash lasted a frame or two; one run without it fits the dot
  working and fits missing it. Tefa's eyes decide (VR USER).
