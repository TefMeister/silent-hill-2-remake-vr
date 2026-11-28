# /gs 2026-11-28: the OPEN heading has words inside its date brackets, and three invented tags

1. `claude-memory/status/silent-hill-2-remake-vr.md` line 93 reads `OPEN (2026-11-25 18:4x, /pd, Opus: ...)`. gate-scan
   accepts only `OPEN (YYYY-MM-DD):`, so it drops the whole block and `/gates` shows none of this project's rows. Fix:
   `OPEN (2026-11-25):` with the rest moved onto the next line.
2. Dated tags outside the eight names (they read as claims but count as nothing):
   - `engine-research/ENGINE-DOSSIER.md:493` `[inferred, n=1]`
   - `modding-notes/2026-11-21-tune-o-matic-first-run.md:33` `[inferred, n=1]`
   - `modding-notes/2026-11-21b-reader-tune-o-matic-live-safety.md:53` `[inferred ...]`
   Most likely `[inferred-static ...]` or `[hypothesis]`; read each line before choosing.
   Also undated `[inferred]` in the dossier (lines 258, 290, 362, 410) and the two 2026-11-21 reader notes in
   engine-research/: same fix, with a date.
