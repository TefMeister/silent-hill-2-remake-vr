# 2026-12-29 (Build PC, /lm Opus, PRETEND headset only): b210 tried alone; the crash 138 s after a start is one event with SH2-079's

Tefa, 2026-12-29: "yes please, start work in a new window, but you can only use pretend headset". So: nothing here is seen on the real headset. What
the pretend headset shows counts; what it does not show is not proven gone (it missed faults of this game before).
Scripts: `dev-archive/recon/2026-12-29-b210-alone/`. Logs of the runs: kept outside the repo.

## 1. New Game with a late key (SH2-142, F-665)

- **Correction:** Tefa's clean New Game on b209 (2026-12-29 00:28) had the first cut 2.8 s after the load screen. That is a QUICK key, which never crashed on any
  build. It says nothing about the cure; the board had counted it.
- b210, key 9.0 s after the load screen, six tries (02:49 to 03:04): **6 of 6 clean** `[measured, pretend headset]`. First cut 9.4 to 9.5 s, body fixes before the cut 0, James left
  alone at 0.0 to 0.2 s, free again 1.4 to 1.5 s after the cut; each ran to 155 s or more, so past the clock of section 2 too.
- **The control says those six alone prove little:** b208 (before the cure), the same key, 3 of 3 clean as well `[measured]`, though it did 2 body fixes before the cut. The crash needs
  something more than a late key.
- **THE CAUSE, from the exe and all twelve crash reports of this kind (November to tonight)** `[measured from the reports; the loop read in the exe]`. At the end of a frame the engine walks its list of
  components that still have something to finish (exe + 4C60900, the loop at 4C60C10). It notes the list's end before it starts and stops only when its place is EXACTLY that number. In every one
  of the twelve: noted end 2, place 3, no entry in use any more. So a third component came onto the list while the walk ran, all were taken off, the walk stepped from the last entry straight to the new
  end, never met the old one, and read what lies behind the list. An engine fault; not a freed object, not our body code as such. `recon/2026-12-29-b210-alone/dumpwalk.py` reads it out of a report.
- What touching James's body behind the load screen has to do with it: it makes it likelier `[hypothesis]`; WHICH component comes on third is not known.
- **The engine's clean-up of unused objects is not needed for it.** Set to every 2 s: 1 of 3 on b208; every 0.3 s: 2 of 4; as shipped 0 of 3 tonight and 4 of 10 on older builds `[measured]`. Too few to say
  whether it makes it likelier. (Said too early during the night that it was the trigger; it is not shown.)
- **The guard, `endwalk.cpp` (b211):** stands at the read in that loop. Past the list's end as it is NOW = the walk is over. `endwalk_test` runs the game's own loop, copied from the installed exe, over such a
  list: as it is, it reads the rubbish; with the guard it stops. 16 of 16 `[verified-numerically]`. The log says "walked past" for each time.
- **The guard in the real game (b211, pretend headset), b208's way put back and the clean-up at 0.3 s, five late New Games: no crash in 5, and one catch**: try 2, 03:32:18, "walked past its list 1 time(s)", load
  screen still up, the moment b208 died at; the game went on into the cutscene `[measured, n=1 catch]`. The same settings on b208: 2 crashes in 4.
- `sh2vr_nobodyhold.txt` in the profile (b211, a test only) puts b208's way back, so that the scene can come up and the guard has something to catch.

## 2. The crash in play, 136 to 141 s after the start (SH2-145, F-668): read from the exe and the reports, no game

- **It is the crash of SH2-079 one step further on** `[inferred-static, from the exe and ten crash reports]`. A character's combat component ticks its
  parts (exe + 2AFCD80). Two of the parts ask the GAME MODE for a manager: exe + 2AE8D50 (its field + 0x408) and exe + 2AE8D70 (+ 0x400). Both answer null when the
  world has no game mode. Several users do not test for that. SH2-079: read of null + 0xA0. SH2-145: exe + 2AD52A2 reads (null + 0xC8) + 8 = **0xD0, the very
  address in all three reports**. The same function tests the same answer 0x32 bytes earlier and goes on.
- Seven crashes at the first place until b196 put a guard there; three at the second place since, none at the first `[measured]`. The guard's line "the manager was
  missing" never came in 92 logs because the game went in the same tick, before our once-a-second line. The guard did not cure the event, it moved the crash.
- **The clock is exact when counted from the injector's log, not from the game's start: 124.2 to 125.2 s in nine of nine** `[measured]`, while James came into play
  anywhere from 68 to 89 s. The engine's clean-up of unused objects runs every 61.1 s by default: the second one would fall at about 124 `[hypothesis]`.
- No timer of two minutes in our own code or the pack's scripts `[read]`.
- Not known yet: WHO asks (which character), and why its world has no game mode at that moment.
- `modeguard.cpp` (written, SH2-145): stands at the two calls without a test (2AD52A2 and 2AD2B4B); no manager = counted, a block of zeros handed back (an empty list,
  answer "no", what the game itself concludes at its tested call), and the asker, its world and that world's game mode are named in the log at that moment.
  Test `modeguard_test` 10 of 10 `[verified-numerically]`.

## 3. The flashlight (SH2-183, F-761), b211, prison gun room, pretend headset

- Switched 16 times with the game's own key (F posted to its window): **the late step ran at every one, 16 of 16**: 36 to 44 of the game's values dimmed before the picture after "off", 12 to 18 after "on"
  (both lights together); the light reads 13.4 when on, 0.0 when off `[measured]`.
- **Twelve of them recorded, the window and the simulator's preview, every frame looked at** (`torchclip.py`, checked on made clips first): the lit wall stays at its steady level up to the switch and
  then only falls; highest frame around a switch 0 % over the steady level in the window, at most 7 % (0.6 of 256) in the preview. No flash in 12 `[measured, pretend headset]`.
- **THE CONTROL, b209, the build Tefa saw it on, the same place and the same check: 8 switches of 8 with a flash**, the lit wall at +98 to +131 % over its steady level for a moment (window; +109 to +139 % in the
  preview) `[measured]`. So the check sees what Tefa saw, on and off alike, and b210's late step takes it away. Left for Tefa: a look in the real headset.

## 4. The garage on the road to town, Shaders and Shadows on High in the game's own menu (SH2-179, F-753), pretend headset, b211

James at (21022, 30818, -339), the settings read back from the game's own file (both rows 2), no snapshots, window and preview recorded and every frame compared (`flashscan.py`).

| Part | probes budget | standing | flashing frames | largest step of any one tile, preview |
|---|---|---|---|---|
| a, as installed | 0 | 50 s | 0 of 2,315 | 1.0 of 255 |
| b, tuning off, the game's own value | 300 | 50 s | 0 of 2,264 | 0.7 of 255 |
| a2, as installed again | 0 | 50 s | 0 of 2,169 | 0.8 of 255 |

- **Standing still: nothing flashes, neither with our calm glass nor with the game's own 300** `[measured, pretend headset]`. So this did NOT reproduce F-753, and says nothing about whether the calm glass cures it.
- **WALKING, F-753 IS REPRODUCED, for the first time** (VR Bench's stick, 44 s to and fro, both rows High, no snapshots) `[measured, pretend headset]`:

| Part | probes budget | flashing frames, window | flashing frames, preview | the flash |
|---|---|---|---|---|
| walk a, as installed (b211) | 0 | 0 of 2,297 | 0 of 2,082 | none |
| walk b, tuning off, the game's own value | 300 | 2 | 4 | three moments (6.6, 13.7, 43.1 s into the clip), ONE frame each, the whole picture 25 to 32 % brighter |

- Looked at frame by frame: for one frame the walls, shelves and tyres of the whole room light up; in the preview (both eyes) at 13.7 s it is the RIGHT eye only.
- Fits Tefa's words: "started flashing bright reflections like pulsing but not in order, but randomly doing it while i was stnding and differently when i was moving". (Standing: not seen here.)
- The first garage run (03:47) meant to walk too and stood still: with VR Bench off neither its stick nor the connector's pad reaches James.
- **THE SAME AGAIN, LONGER, BY TURNS IN ONE START (a b a b, 60 s of walking each): 0 flashing frames in all four parts**, about 2,800 to 3,000 game frames each, window and preview `[measured]`.
  Before each part all 17 settings our tuning touches were read (`rowsread.py`): only the budget changes between the parts. (`sh2vr_notune.txt` does not put our other rows back, it only stops
  our tuning from putting them again; b = everything ours but the budget.)
- So the flash of walk b is real (two recorders saw the same frames) but RARE, and "the game's own 300 brings it" is NOT shown: 3 flashes in 164 s of walking at 300, all within 37 s; 0 in 164 s at 0.
- Ruled out as the trigger: our painted power lines being handed over afresh (`wirepaint: 160 spans handed`). It comes every 3 s in every walk; the flashes (03:56:09.5, 16.6, 45.9) fall 0.4 to 2.4 s after one.
- Seen on the way, F-760 once more: the first part of a start is drawn at 58, every later one at 67, because the settings file is read again when the test writes to it.
- **TEN MORE MINUTES, by turns in one start (a b five times, 60 s of walking each, all at picture size 67): 0 flashing frames in all ten parts**, about 31,000 game frames in the window and 29,000 in
  the preview `[measured, pretend headset]`. Read before each part: only the budget changes.
- **THE SUM: at the game's 300, 464 s of walking, one cluster of three flashes in 37 s of one single start; at our 0, 464 s, none.** So: the flash exists without snapshots and without the headset, it is rare,
  and NO setting is shown to bring it or to cure it. F-753 stays open. Not known what was special about that start (03:54:33); its log has nothing at the three moments. Next time: record every walk
  anyway and let `flashscan.py` look; a second cluster would give something to compare.

## 5. Our snapshots CAN be seen, and worse than thought: a black right eye for one frame (SH2-184, F-762); and why their left eye was noise (SH2-106, F-509)

- The garage, menu as Tefa has it (Medium), James standing, 15 s without, 15.4 s with 29 snapshots, 15 s without (`garage_runs.sh c`, `snapscan.py`), b211 `[measured, pretend headset]`:

| Stretch | whole picture's largest step, window | preview | longest a frame stood |
|---|---|---|---|
| before | 0.19 % | 0.32 % | 33 / 50 ms |
| **with snapshots** | **wholly black for one frame, 23 times** | **the right eye black, 18 times** | 33 / 50 ms |
| after | 0.18 % | 0.33 % | 33 / 50 ms |

- Only ever the RIGHT eye. No frame stood longer, so writing the file inside the DLSS call is NOT the trouble.
- **CAUSE, shown without the game** (`tests/eyeshot_test.cpp`: the real `eyeshot.cpp` on Windows' software graphics card, a made-up "game" round it): the snapshot was a DRAWING on the game's own list. After DLSS the
  game puts back only what DLSS changes (heaps, root signature, program); our target, viewport and scissor stayed, and the game's next drawing landed in OUR picture: 0 % of it in its own. `[measured in the test]`
- **CURE: a compute step in place of the drawing** (touches only what DLSS overwrites right after): the test's game picture is 100 % drawn again. In **b212** (installed).
- **F-509 falls out of the same reading**: both eyes' pictures were named in ONE shared place, which by the time the card read it held the right eye's picture; so the left half showed the rubbish beside the right eye.
  Old code: left half 0 % the left eye's own; now each eye has its own places: 100 %.
- What it means for Tefa's words ("it really must have been you taking shots of the game. and nothing since you stopped"): Tefa was right, for the garage on b209 at least. It is NOT the flash of section 4: no snapshot
  was taken in those walks, and that one is brighter, not black.
- **b212, the same test in the same place: 29 snapshots, 0 frames that differ.** The whole picture's largest step is 0.24 % with snapshots against 0.19 and 0.21 % without (window), 0.32 against 0.33 and 0.32 %
  (preview); one of the 29 pictures looked at: both eyes clean `[measured, pretend headset, 2026-12-29]`. F-762 and F-509 are fixed.
- Found on the way: the picture tool's ask file and the "runs on behind other windows" switch stayed in the profile after a test run. With them there every start takes one snapshot (one black frame up to b211)
  and the game does not pause behind another window. `quit.sh` takes both away now.

## 6. Where it stands at the end (b212 installed)

- Starts of tonight that ran past the 138 second crash's clock: see `starts.py` (more than 135 s after the injector's log began): 14 (6 on b210, 6 on b211, 1 on b212, 1 on the control b208), none crashed, none said "nobody to ask". So F-668's guard
  has not been needed yet; the row stays open.
- Only a person can settle: the flashlight switched on and off against a wall in the real headset; a New Game with ten seconds of waiting at "press any button to play"; the garage in the real headset with
  both rows High and nobody taking snapshots (F-753, rare).
- Next: one far-light store read by both eyes (SH2-091), then OFXR-Bridge in the launcher (SH2-173).
