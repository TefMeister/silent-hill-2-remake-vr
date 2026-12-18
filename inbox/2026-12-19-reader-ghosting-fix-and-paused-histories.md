# 2026-12-19, reader for [ID SH2-045]: the injector's ghosting fix, per-eye histories, and what a pause changes in the view

Read-only: our notes, our source, the profile's `config.txt`, and the kept logs of 2026-12-18 evening. Nothing run.

## A. The injector's source and its ghosting fix

- **The source is not on this PC** `[measured: searched both drives for FFakeStereoRenderingHook*, 2026-12-19]`. The
  same was found on 2026-11-22 (`engine-research/readers/2026-11-22-mod-uevr-scene-state-race.md`, "Source"): the
  11-12 reading used a scratch clone of PureDark/UEVR, branch AFW, commit fc8de10, which is gone. So no fresh
  file:line quotes; what follows is what those two readings wrote down.
- **What the fix does** (`engine-research/readers/2026-11-12-mod-uevr-2d-mode-source-reading.md:71`, `[read]` then):
  `VR_GhostingFix`, FFakeStereoRenderingHook.cpp 3203-3224: "Only swaps scene states under alternating methods; with
  method 0 nothing." The 11-22 reader (from the injector's program file, `[inferred-static]`): with the fix on, the
  mode alternating and the view being eye 1, the injector takes the first of the game's scene states it has seen that
  is not eye 0's, keeps that pointer and writes it into eye 1's view options every frame; it re-picks only when eye
  0's state changes and after 90 frames. Nothing in either reading mentions the game being paused or a read-only
  previous-frame flag.
- **Our profile runs method 0** `[measured]`: `config.txt` line 100 `VR_RenderingMethod=0`, line 80
  `VR_GhostingFix=false`; startsafe says so at every start; the logs of the evening hold no "Setting scene state" or
  "Inserting new scene state" line at all (0 in the 23:05 start).
- **So in this profile the ghosting fix should do nothing, on or off, and the two eyes do NOT share one record**
  `[inferred from the above + measured]`: in every start the reflections probe names two different eye records
  (for example 0x...8020 and 0x...D560, 23:22 start) and lightshare finds two in the local player. The line in
  `ghostfix.h` ("with it off both eyes share one picture memory") was written on 2026-11-22 under method 3
  (alternating eyes); it does not describe method 0.

## B. What our notes already say

| file | claim | tag there |
| --- | --- | --- |
| `modding-notes/2026-11-12-the-warp-crash-and-the-dlss-ghost-on-the-real-headset.md:80` | each eye has its own DLSS instance and history; "the ghost is not two eyes sharing one history" | `[inferred-static from the log]` |
| `modding-notes/2026-11-22-start-crash-is-not-window-view.md:140, 177` | fix off = one picture memory (DLSS history): shimmer, hand trails, weapon not solid (Tefa, worn); under method 3 | Tefa's words + `[inferred]` |
| `dev-archive/native/src/ghostfix.h` | fix on from the start: crash 3 of 11, off 0 of 20; on by hand in play: fine, n=2 | `[verified-live 2026-11-22, simulator]` |
| `settings.h:191` | fix off since b075, Tefa worn 2026-12-09: "it looks fine for now" | Tefa's words |
| `modding-notes/2026-12-05c...:99`, `2026-12-05d...:23` | two DLSS features, one per eye, two evaluates a frame, each its own history | `[inferred]` / measured from dlssprobe |
| `modding-notes/2026-12-18e...:18, 31, 45, 78` | view + 0xA490 bit 0 = the record is read-only this frame (the blend step then stores nothing), bit 3 = last frame's camera not valid | `[inferred-static]` |
| `modding-notes/2026-12-18f...:15, 40, 85` | on the real headset the probe stayed clean THROUGH the pauses: as drawn, history used, read-only 0 | measured live |

Nothing in the notes says a paused game freezes the previous-frame info; the one measurement says the opposite at
the reflections' blend step. I checked it again: all 384 probe lines of the 23:05 start, 137 s of them under one
menu pause, read "read-only 0" `[measured]`. No kept log holds a "read-only 1" line at all, so that bit has never
been seen set: either a pause does not set it here, or the bit is not the one the note thinks (unproven both ways).

## C. What a pause DOES change in the view, already in our logs and not yet in a note `[measured]`

pausediff's last line of the 23:05 start (5,910 looks in play, 589 paused; steady in each, different between), beyond
the mouse pointer's bytes:

- **+0x261C, +0x2650, +0x2654, +0x603C, +0x8B4C: 0x16 (22) in play, 0 paused**, both eyes. The same in the 23:12,
  23:22 and 23:51 starts.
- +0x2978: 1 in play, 0 paused, both eyes.
- Two look-alike blocks 0x2B10 apart (from +0x603C and from +0x8B4C): about twenty single flags 1 -> 0 and three
  4 -> 0 in each, both eyes.
- **Left eye only:** +0x5A89 3 -> 2, +0x8C04 4 -> 1, +0x8C1C 4 -> 1. The right eye's list has no such lines.
- The list is cut at 60 entries (`PAUSEDIFF_MAX_SAID`), so more lie beyond +0x8E0D (the mask at +0xA494 is one).

So with the world paused each view loses "22 of something" and a set of per-pass flags: the look of a list of things
gathered afresh every frame only while the world runs (moving effects, for instance), and of the passes that draw them.

### The most likely way `[hypothesis]`

Not the ghosting fix and not a frozen history. A paused world hands the renderer none of its per-frame things (the
22), so one drawing step that normally fills a picture for the reflections of the layer in front (see-through
surfaces, effects) has nothing to do and is left out, while a later reflections step in the SECOND view still reads
that picture. Unwritten, it shows whatever last sat in that memory: with sharing on, colour junk; with sharing off,
the last full-size finished picture, read at the right eye's inner-size pixel positions (hence the zoom and the edge
at column 3072). The left-eye-only changes above are where the eyes part.

### One live reading to confirm or kill it

With the mess showing under the engine's pause: set `r.Lumen.TranslucencyReflections.FrontLayer.Enable 0` (and, if it
exists, `...FrontLayer.Allow 0`) and take a picture. Clean = the unwritten picture belongs to that front-layer
reflections path. Still messy = killed; then raise `PAUSEDIFF_MAX_SAID` and print the three left-only bytes for both
eyes, which names where the second view differs.

## Limits

- No injector source was read today; section A rests on two earlier readings, one of another commit.
- The 22 and the flags are not named: no engine source here, and the offsets were not traced in the program file.
- The cvar names in the test are the stock engine's; whether this game's build has them is for `cvardiff.py` to say.
