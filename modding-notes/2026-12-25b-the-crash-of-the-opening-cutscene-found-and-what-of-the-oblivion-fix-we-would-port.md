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

## 3. Build b196: built, tested at the desk, installed, NOT RUN

All 24 unit-test programs pass (four new ones: the guard's bytes are really run, called the way the game calls them), the tools' own
tests pass (`dev-archive/tools/tests/test_tools.py`, 10). Back to b195: `builds.py restore silent-hill-2-remake-vr 195`.

| ID | What | Switch in the profile | What a run has to show |
| --- | --- | --- | --- |
| SH2-079 | the guard in front of the crash (`volumeguard.cpp`) | `sh2vr_novolumeguard.txt` = off | at the start "volumeguard: standing at exe + 0x2AD1F1D"; New Game left running past 150 s; "the manager was missing N time(s)" = the moment came and did not crash |
| SH2-073, SH2-089 | the world black in both eyes while the load screen is up, then 1.5 s fade in (`loadblack.cpp`, `loadscreen.cpp`) | `sh2vr_noloadblack.txt` = off | Continue, a load from the menu, a death, a load straight into a cutscene: pictures of both eyes black but for the load screen; "the world fades in"; the log lists what is on the screen when the load screen comes |
| SH2-064 | what the long frames are made of (`hitchlog.cpp`, dev only) | `sh2vr_hitchlog.txt` = on (a number in it = the long frame in ms, else 20) | a walk on new ground, then the same walk again: the summary lines compare long frames with ordinary ones |
| SH2-138 | a command left in `sh2vr_newgun.txt` is not run at the start | none | "tommy draw" left in the file before a start: nothing drawn |
| SH2-085 | three log warnings gone (door templates, the volume question, the distance-field call) | none | no "call refused: EncompassesPoint" |

**The black, how far it goes.** It begins when the game's load screen is on the screen. Tefa's "the 2D part fades to black much sooner than the
rest" (after Continue) is cured only if the load screen is what fades there; if another panel does, the new log line names it. The fog
closing in round the player in a circle is not built.

**The recorder's blind spots:** programs taken ready-made from a pipeline library, the engine's own rubbish collection, waiting for the card. If the
long frames have none of the four things in them more often than the ordinary ones, the cause is one of those.

## 4. Three measuring switches had been left on since 18 and 19 December

`sh2vr_cmdcount.txt` (counts every graphics command), `sh2vr_reflprobe.txt` and `sh2vr_rdglist.txt` (listen in on every picture the renderer
makes) were tools of the solved SH2-045. By the files' dates they were on since then; in all 40 kept runs of 2026-12-22 to 12-25 they were
`[measured]`, the frame times of 2026-12-24 included (on in all three ways, so that comparison stands; the milliseconds themselves may be a
little high). Moved, not deleted, to
`sh2vr_switched-off-2026-12-25/` in the profile. What they cost is not measured `[hypothesis: a few tenths of a millisecond]`: one A/B at the next run.
`sh2vr_placelog.txt` stays (one line a second, the place of every screenshot).

## 5. The test tools

- `eyeshot.py` (F-604, SH2-136) judges both halves, names the eye, and takes the picture again (up to three) when it is not clean: the same
  fault in every picture is the eye's, one that changes was the tool's. Checked with made-up pictures, the 04:43 one no longer exists.
- `cvar_ab.py` and `waterfall.py` (F-304, SH2-057) keep the settings file's own lines in force and put the file back byte for byte, also when
  broken off; `run-sim.ps1` copies the saves away first (`saveswap.py start here`, new).
