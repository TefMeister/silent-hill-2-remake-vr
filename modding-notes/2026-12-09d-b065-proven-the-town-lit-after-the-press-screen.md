# 2026-12-09d: b065 proven on the pretend headset: the town is lit right after the press screen (/lm, Opus)

Row `[ID SH2-035]`. b065 as installed by the 2026-12-09c /pd (`sh2vr.dll` matched the record, `deployed.sh check` OK).
Pretend headset (the mod's launcher, `--sim --no-install`), Tefa's preset unchanged, Continue = the town map board.
Tool: `dev-archive/recon/2026-12-09d-b065-load-screen/pressrun.py` (`launch|reload WAIT_S tag`: one load, WAIT_S
seconds on the press screen, ONE Enter, eyematch and the log's `lightfresh:` lines). The run's log is kept beside it
(`log-run.txt`).

## 1. What happened `[measured 2026-12-09, n=4 loads]`

| load | time on the press screen | log | eyes 15 s after (left / right) |
| --- | --- | --- | --- |
| 1, from the start | 41 s (prompt seen on the picture before the press) | "the load screen is up" at the load; "went away after about 42 s"; refreshes 2 s and 10 s after | 48.2 / 47.7 (0.99) |
| 2, reload | a press at 3 s was ignored by the game; a second press at ~33 s | "is up"; "went away after about 33 s"; two refreshes | 49.5 / 49.6 (1.00) |
| 3, reload | (the helper's loop stopped on an old log line; no press sent; left by hand) | "is up" | (screen still up: 1.8 / 2.8) then after the press 51.5 / 51.3 |
| 4, reload | Enter every 1.5 s from the pawn: taken at about 5 s | "is up"; "went away after about 5 s"; two refreshes | 57.6 / 57.5 (1.00) |

On b064 the same 40 s wait gave 15 / 15 (pitch dark). **The section 4 table's "fixed" row, every time.** No crash,
no crash folder; the game closed by its console `quit`.

## 2. Learned

- The prompt is drawn by the blueprint `LoadingScreenWidget_BP_C`, a child of the native `SHLoadingScreenWidget`; the
  class check finds it `[verified-live 2026-12-09, n=4]`. The 2026-12-09c "not established" is closed.
- The game ignores a press on that screen for its first few seconds (3 s: ignored; ~5 s: taken) `[measured 2026-12-09,
  n=1 each]`, likely the start panel's `MinInputTimer`. This explains the 2026-12-09b "three presses not taken".
- The brightness differs from load to load (48 to 58) with the eyes always level; the camera ends up a little
  differently each time. Not a fault.

## 3. NOT established

- Whether Tefa sees both eyes the same in the real headset after a load and through a walk: his test (/ms).
- A death reload and a cutscene-ended load: not run.
- The press-screen picture of load 1 was deleted by a tidy-up of the small copies (seen and read before that);
  load 2's picture shows the same prompt.
