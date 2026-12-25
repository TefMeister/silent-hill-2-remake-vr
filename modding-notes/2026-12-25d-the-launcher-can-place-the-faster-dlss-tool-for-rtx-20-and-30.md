# 2026-12-25 (d): the launcher can place the faster-DLSS tool on RTX 20 and 30 cards (SH2-076)

/pd, Opus, no game running. Tefa, 2026-12-19: *"this is something to add to the launcher though and i have someone who can test the functionality
later when the mod is out"*. **Built and tried with made-up files; the tool itself was never downloaded or run, and nobody has tried it on such a card.**

## The tool, read again on its own page (release 0.4.3-bugfix2, 2026-12-06) `[reported]`

- `sdli1995/dlssg_for_sm86`. DLSS cheaper on RTX 30 and 20 at **Performance and Ultra Performance only** (its `Auto-PERF`; Balanced and up stay as they
  are); its own figure about +10 % frames. Needs NVIDIA driver 580 or newer. Frame generation is a separate switch, independent of it.
- It gets into the game under the name of a Windows library the game loads. Default `version.dll`; `winmm.dll`, `dbghelp.dll` and others lie in its
  `alternatives` folder. Never two at once.
- Licence as read on 2026-12-19: its own code MIT, the NVIDIA parts in its download not. So nothing of it is in our package.

## The check the row asked for: is `version.dll` free in the game's exe folder?

**No, not on every PC** `[measured, this PC]`: the 21 Sacraments patch puts Ultimate ASI Loader there under that name. Nothing of ours or UEVR's uses it. The
game's exe loads `VERSION.dll` and `WINMM.dll` by itself at start and `dbghelp.dll` later `[measured, import tables]`, so the second name works where the
first is taken `[inferred-static]`.

## What was built (`dev-archive/launcher/src/oldercard.*`)

- `SH2VR.exe --older-card page` opens the tool's page; `--older-card <unpacked folder>` places it; `--older-card off` takes it out. For players:
  `RTX 20-30 faster DLSS.bat` in the package (double-click = page, drop the folder on it = place). README step 5.
- Only on a GeForce RTX 20/30. Off by default: a start on such a card says one line about it, until it is in or was refused with `off`.
- Its settings are changed in two lines: frame generation off, `[SuperResolution] Mode=Auto-PERF`. A settings file that does not have those lines is refused.
- Somebody else's file is never replaced; a tool put there by hand is never touched. Every file is in the install record, so the mod's
  uninstall takes it out as well, with the log and cache the tool wrote.
- `install.cpp`: placing and undoing are now functions of their own (`place_files`, `take_out_under`, `undo_entry`), used by the uninstall too.

Tests: `tests/oldercard_test.cpp` (in `run.sh`: 28 of 28 programs pass) and `tests/oldercard_files.sh` (13 checks in a throw-away folder: pass). With the tool's real
settings file exactly those two lines change `[verified-numerically]`.

## Left

Tefa's tester, after release, on a real RTX 20 or 30: does it load, does VR still start, frames per second at DLSS Performance with and without.
Watch for: our own DLSS handling and PureDark's build both sit on the same NVIDIA library.
