# The robot's run of b179 (2026-12-23, 15:18 to 15:38, pretend headset, save `prison-armory-all-weapons`)

Write-up: `modding-notes/2026-12-23f-...`. The run of b178 just before it: `../2026-12-23f-b178-robot/`.
Play a step file: `python ../../tools/sim/play.py <file>.txt [out=pictures shot=<word>+<seconds>]`; beside it `modewatch.py <seconds>`.

| File | What it tries | Result |
| --- | --- | --- |
| `pump-and-draws.txt`, `pump-after.txt` (run-31, 32) | F-554: shoot, no pump, put away, draw another; then pump and shoot | every draw comes, the pump stays owed |
| `hasty-draw.txt` (run-33) | a draw asked while the game chambers | refused, then came by itself 0.2 s later |
| `rifle-lock.txt`, `rifle-lock-control.txt` (run-34) | DC-006, both orders of letting go | 18 cm at each lock, pictures alike (`_sheet1`) |
| `inventory-pull.txt`, `menu-held.txt` (run-35) | DC-007 | 10 rounds stay 10; no pipe; the next pull fires |
| `swap-short.txt` (run-36, 38, 45, 46) | our three guns one after the other, then away | the pistol came back by itself 2 of 9 (F-560) |
| `revolver-away.txt`, `back-by-itself.txt`, `back-after-empty.txt` (run-37, 39, 40) | what brings the pistol back | 15 of 15 clean: not a shot, not an empty pull, not two guns |
| `shotgun-shell.txt`, `pistol-reload.txt` (run-42 to 44) | loading by hand as before | shells 5 to 6, magazine and slide pass |
| `hide-pieces.py` | F-555: the sawn-off's pieces switched off from outside | back in 0.5 s, 8 of 8, twice |
| `picture-on-part.py`, `give-layout.py` | a picture file on a gun part | seen: green, red, squares (`_sheet3` to `_sheet5`) |
