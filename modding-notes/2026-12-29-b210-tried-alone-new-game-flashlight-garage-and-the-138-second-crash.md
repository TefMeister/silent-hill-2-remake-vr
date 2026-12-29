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
- **Is it the engine's clean-up of unused objects?** (`gc.TimeBetweenPurgingPendingKillObjects`, 61.1 s as shipped) `[hypothesis]`. With it at 2 s, b208 crashed 1 of 3 (95 s after the start,
  exe + 4C60C37 <- 49DABDD <- 4AD784A, the place of F-665, in the same frame as the first cut) `[measured, n=3]`. That is no more than the 4 of 10 the older builds did without any change, so
  it proves nothing yet. And a clean-up also fell between our body fix and the cut in the two clean tries (7 s apart, one every 2 s), so "a clean-up between the two" is NOT enough.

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
