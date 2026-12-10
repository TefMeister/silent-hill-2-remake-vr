# 2026-12-10e: shadows on the nearest lamps only (b080), every save named (/lm, Opus, the pretend headset)

Prompt C of `claude-memory/next/silent-hill-2-remake-vr.md`, rows SH2-050 and SH2-049. Tefa away; two starts on the
pretend headset (armory, then the town start), both closed by the window's own close (the live checker booked
"crashed" at exit: the known false alarm), saves put back by `saveswap.py end`, 14 files the same by hash each time.

## 1. Every save slot has a name (SH2-050) `[measured 2026-12-10]`

- **The saves carry their own place label in plain text** near the top of each `SaveGameData_N.sav`
  (`Autosave` / `SavePoint`, then a name like `EastCity_Start_A`). So the slots could be named WITHOUT loading each
  one: `strings -n 8 SaveGameData_N.sav | head`. Kept with `saveswap.py keep`:

  | name | slot | the file's own label |
  | --- | --- | --- |
  | `town-start-big-map` | 1 | Autosave EastCity_Start_A. **Confirmed by a load and a picture**: James at the big Silent Hill map (`dev-archive/recon/2026-12-10e-shadow-lamps/town-start-big-map.png`) |
  | `first-encounter-autosave-a` | 2 | Autosave EastCity_FirstEncounter_A |
  | `town-further-on-james-is-killed` (kept earlier) | 0 | Autosave EastCity_FirstEncounter_A: **the street of the first Lying Figure**, which probably explains why James was killed there standing still |
  | `room-after-garage` | 5 | SavePoint EastCity_RoomAfterGarage_M (the save point past the garage-door crawl) |
  | `martins-street-savepoint` | 7 | SavePoint EastCity_MartinsStreet_M (slot 8 is a near twin, not kept) |
  | `prison-armory-all-weapons` (kept earlier) | 3 | PrisonGunRoom |
  | `prison-gun-room-b`, `prison-gun-room-c` | 4, 6 | PrisonGunRoom (older armory saves) |

- Only the town start was loaded to check; the others are named from their label `[measured: label read; place not
  seen]`. A run from a named save is now proven twice (armory, town start).

## 2. b080: shadows on the nearest N lamps only (SH2-049) `[compile-verified; measured 2026-12-10, simulator, armory, n=2]`

- `dev-archive/native/src/shadowlamps.cpp`, switch file `sh2vr_shadowlamps.txt` in the profile, **OFF by default**
  (no file = nothing runs): `0` = count the lamps only; `N` = CastShadows stays on for the N nearest lamps the game
  made cast shadows, `SetCastShadows(false)` on the rest; all put back at 0 or when the file goes. A lit lamp stays
  lit 2 m past the cutoff (no flicker between two lamps at the same distance). The flashlight's lights are skipped.
- **The count (a):** 1118 local lights in memory at the armory; **570 within 40 m of James, every one of them
  Movable** (no static or stationary lamps: nothing is baked), **153 of those cast shadows**. N = 8 switched 383 lamps
  off across the whole loaded world. The full list costs 0.4 to 0.9 ms to build (every 10 s).
- **The saving (b), measure.py, inner size 58, against count-only:**

  | keep | run 1 | run 2 |
  | --- | --- | --- |
  | 8 | -0.80 ms | -0.68 ms |
  | 4 | -0.28 ms | -0.40 ms |
  | 2 | | -0.42 ms |

  About **0.4 to 0.8 ms**, and not more for fewer lamps: the saving comes from the FAR lamps; keeping the nearest 8
  costs nothing over keeping 2 `[measured n=2; the base drifted up to 0.5 ms between readings]`.
- **What it costs the picture (pictures `armory-keep-0/8/4.png` in the same recon folder):** a lamp without shadows
  lights through walls. The dark cell behind the left window is black with every lamp's shadows, faintly lit at 8,
  its bars clearly lit at 4. So: **worth Tefa's eyes, left OFF.** Prediction for the headset: 8 or more is where it
  stops showing; the leak shows most in dark rooms next to lit ones.
- **(c) The thread check on b079 (b080 with the switch asleep is the same build):** `threads2.ps1` + `waitstacks.py`:
  80.4 frames a second; **the RHI thread 97.9 % busy, 12.2 ms of a 12.4 ms frame**; the render thread 8.3, the game
  thread 7.8 `[measured n=1]`. Still the limit after b079.

## 3. The reader's findings (inbox `2026-12-10-reader-lamp-shadows.md` and `-2.md`)

- The game uses classic shadow maps (not virtual ones); every lamp keeps a cached shadow picture, and
  `SetCastShadows` re-creates the lamp: switching one back on redraws its shadow picture that frame `[reported]`.
  Worth adding if the switch goes in: at most one lamp back on per frame.
- **A better shape to try next:** `SetForceCachedShadowsForMovablePrimitives(true)` (exists in the exe, one bool
  `bNewValue` `[measured]`) on the N nearest lamps only: James, his gun and enemies get their shadows back from the
  NEAR lamps, while b079's saving stays for every far lamp `[reported, unproven]`. That answers b079's one visible
  cost instead of adding a new one. One A/B with an enemy under a near lamp settles it.
- Lamps are not culled behind walls, only by view and distance; the "is it drawn" flags are `bAffectsWorld`,
  `bVisible`, `bHiddenInGame`, the owner's `bHidden`, `Intensity`, `AttenuationRadius`, `MaxDrawDistance`.

## 4. Small things

- The module logs its `scan:` line every 10 s for the first 40 scans: too chatty; log it only when the count
  changes (fix with the next build of this file).
- Gold Digger: this session's two runs read and marked; 110 older SH2 items (since 2026-12-03) still wait for a
  `/lanes:gd` round.
