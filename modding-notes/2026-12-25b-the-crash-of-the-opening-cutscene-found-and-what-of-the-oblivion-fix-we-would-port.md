# 2026-12-25b (/pd, no game running): the crash seen ten times has a cause, and which of the Oblivion fix's parts are worth porting

Continues `2026-12-20d` (what the Oblivion performance fix teaches us) and SH2-079 / F-487 (the crash at exe + 0x2AE8984).
Everything here is read from the game's program file, our own logs and the fix's public source. Nothing was run.

## 1. The crash at exe + 0x2AE8984, reading address 0xA0 `[inferred-static 2026-12-25]`

- The function there (exe + 0x2AE8970) walks a list of volumes and asks "is this point inside one of them?". The list hangs on
  the game's **streaming-volume manager**, at + 0xA0 (count at + 0xA8). The crash is that function called with NO manager.
- Who calls it: exe + 0x2AD1E80, run from a component's own tick (exe + 0x2AFCD80). It fetches the manager with
  exe + 0x2AE8D50, which reads the game mode's field + 0x408 and gives back nothing when there is no world or no game mode,
  and then uses the answer without looking. Two of the other three users of the manager (exe + 0x2B9C3E0, + 0x2BA04A0) do look; the
  third (exe + 0x2AC5CF0) does not, but has never been seen crashing.
- When: `crashes.py` over the 50 crash records of this PC gives 10 at this spot. **The seven of December all came 136 to 141 s after
  the game's start `[measured, n=7]`**: one fixed moment of the opening cutscene. None since 2026-12-19 22:36.
- So it is the game's own missing check. Whether our mod makes the empty moment more likely (it has not been
  seen without the mod, but nobody has looked) is not known `[hypothesis]`.

**The cure (`volumeguard.cpp`, SH2-079):** the one call at exe + 0x2AD1F1D goes through a few bytes of ours. A manager: the real
function runs untouched. None: counted, and the object's own last answer is handed back, so the caller sees "nothing changed" and asks
again next frame. The bytes around the call are compared first; another game version = not touched, said in the log.
The proof in a run is the line "volumeguard: the manager was missing N time(s)": each such run is one that would have crashed.
**No such line proves nothing**: the moment then simply did not come.

Other groups in the same 50 records: 12 at + 380A03F, 7 at + 4F1AF02, 6 at + 4C60C37 (all November); three graphics-card stops (11-16,
11-19, 12-22 06:54); two at + 404B655 (12-04); one at + 2A92691 reading 0x38 (12-22 16:54); two at + 2A99A7B (the dodge crash,
cured in b188).

## 2. The Oblivion performance fix: may be used, and what is worth using

**Permission:** on 2026-12-25 the author (LTSharpe) said the source on the project's GitHub may be used under its MIT terms. That is the
GitHub source only, not the files of the Nexus page. Anything we take carries their name, a link to the project and the MIT
licence text, and goes only into this free mod and its public repo. We said we would port only what our own measurements ask for.
**Nothing of theirs is in our mod so far.**

| Their part | Verdict for this game | Why |
| --- | --- | --- |
| `RdgSubmitBatch` (grouping the worker threads' lists) | not ported | tried with the engine's own switches on the real headset 2026-12-24: no gain over the game's own way (14.27 / 14.46 ms in the town, 16.73 / 16.52 at the puddles) `[measured, 3 rounds]` |
| `ViewRenameGuard` | not ported | guards a crash of the worker way, which stays off; none of our 50 crash records looks like it |
| `LumenScanCull`, `LumenCardsNarrow` | measure first | nobody has shown that this cost exists here |
| `StreamBehindLoadingScreen`, `DrawBehindLoadingScreen` | not judged | hang on Oblivion's own fade-in |
| `HitchLedger` (what happened in each long frame) | the idea, own code | the first-visit stutter IS measured here (3.4 % of frames over budget on new ground, 0.8 % on known ground, note 2026-12-17b), and what loads in such a frame is the open question of SH2-064 |

## 3. Build b196 (in progress when this was first written; see the end of the note)
