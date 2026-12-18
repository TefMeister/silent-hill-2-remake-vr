# 2026-12-18 evening, desk (/pd, Fable, nothing launched; b098 -> b100): the reflections' blend step is the stock engine's; a probe that reads what it is fed; tonight's "vaults" were squeezes; the weaker-PC option; the start script turned round

Session 18:05 to 18:4x. The game was never started. Tools made: `dev-archive/tools/exexref/` (exexref.py, dispuse.py: text,
cross-reference, disassembly and "who touches this field" look-ups in the game's exe in about 6 s a pass; ghidrust
needed more than two minutes for one text search of the 142 MB exe and was stopped). The exe read:
`SHProto-Win64-Shipping.exe`, SHA-1 `d1c47e0f56925cfbbdfaf5b1ccd4fa9cca0a670e`. Addresses below are exe + offset.

## 1. The double picture [ID SH2-045]: what the exe says

### The step, found

| what | where | how sure |
| --- | --- | --- |
| `UpdateHistoryReflections` (the blend with the frame before) | 0x350C3D0 to 0x350D054 | `[inferred-static]` names the texture "Lumen.Reflections.NumHistoryFramesAccumulated" at 0x350C44C; its shape matches the 5.1 function line for line |
| its ONE caller, inside `RenderLumenReflections` (0x3504590) | the call at 0x3505B95 | `[inferred-static]` one E8 call in the whole exe |
| the view's rectangle this frame (4 whole numbers) | view + 0x2478 | `[inferred-static]` copied to the eye record at 0x350CF89..CFBC |
| the view's eye record (scene view state) | view + 0x2488 | `[inferred-static]` |
| camera cut this frame / a flag byte (bit 0 = record read-only, bit 3 = last frame's camera not valid) | view + 0x199C / view + 0xA490 | `[inferred-static]` 0x350C4FC, 0x350C509, 0x350CF77 |
| the scene buffers' size | scene textures + 0x10 | `[inferred-static]` 0x350C8D3 |
| eye record: the reflections' stored rectangle / its four scale numbers / the stored picture | + 0x12F0 / + 0x1300 / + 0x1310 | `[inferred-static]` read 0x350C872..C8FC, written 0x350CF97..CFDE |
| the engine's scale-number function (`GetScreenPositionScaleBias`) | 0x4F0AC20 | `[inferred-static]` the formula read out; `reflprobe_math.h` copies it, tested |
| `r.Lumen.Reflections.Temporal`'s number | 0x7E190BC | `[inferred-static]` compared with 0 at 0x350C4B5; holds 1 in the file |

### What the step does `[inferred-static]`

1. History is used only when: the Temporal setting is on, the eye record exists and holds a stored picture, no camera
   cut, last frame's camera valid, and **the stored picture has exactly the size of this frame's scene buffers**
   (0x350C51D..C531). Otherwise the frame's own reflections pass straight through.
2. The history's bounds (`HistoryUVMinMax`) are the STORED rectangle (+ and - half a pixel) divided by THIS frame's
   buffer size (0x350C8CB..C95F). The history's place is found with the STORED four scale numbers (0x350C872).
3. At its end, unless the record is read-only, it stores **this view's own rectangle** and the scale numbers made from it
   and the buffer size, and queues this frame's result as the new stored picture (0x350CF77..D017).
4. Nothing else in the renderer (0x3300000..0x3A00000 searched for those offsets with `dispuse.py`) reads or writes that
   rectangle; three other hits are whole-structure copies of something else.

So **the code is the stock engine's and it is right**: it bounds each eye's history with the rectangle that same eye
record was drawn with the frame before. The hypothesis of note 2026-12-18d as written ("the temporal step uses the right
eye's UNSCALED rectangle") is `[disproved]` as a property of the code. It stays open as a property of the DATA at run
time: the stored rectangle can only be wrong if

- (a) the right eye's own rectangle is the full-size one at the moment this step runs (while the rest of the frame draws
  it scaled), or
- (b) a second render uses the right eye's record in the same frame with another rectangle (every such render goes
  through the same one call, so it would be seen), or
- (c) the right eye's record is read-only (bit 0) frame after frame, so it keeps a rectangle and a picture from the start.

The arithmetic of the prediction, redone with the real buffer size: on 2026-12-05 the DLSS probe measured the double-wide
inner picture at 3568 x 1896 on Godlike at 58 % `[measured]`, so the scene buffers are about that size, NOT 6144 wide.
Bounds starting at column 3072 of a 3568-wide buffer still give exactly Tefa's line (71 % of the eye without history at
58.33 %, 25 % at 80 %, 11 % at 90 %; `tests/reflprobe_test.cpp` has the numbers). So a stored rectangle of 3072..6144 in
the right eye's record still explains the LINE; it does not by itself explain a double picture over the whole eye.

### A later engine fix: there is none to copy `[reported]`

Epic lists it as an open engine bug: **UE-220474**, "right eye has artifacts in reflections" with Lumen and stereo,
reproduced in their own sample with pretend stereo, still there in 5.5.4; the workaround given is
`r.Lumen.Reflections.Allow 0`, which is what b098 does. Forum threads say the same for 5.0 to 5.6 ("Lumen reflections
glitching in stereo rendering right eye", "vr templete lumen reflection does not work in the right eye"). Nobody there
names the cause. The engine's source could not be fetched (the account has no access to Epic's repository), so "matches
5.1" above rests on the exe's own shape and on memory of the source, `[reported]` for the source side.

### The probe (b099): `reflprobe.cpp`, switch file `sh2vr_reflprobe.txt`

No file or 0: not one byte of the game is touched. 1: the one call at 0x3505B95 is pointed at a 44-byte stub of ours that
saves the four register arguments, calls our look, restores them and jumps to the real step. The look runs on the render
thread just before the step reads its inputs. One log line per eye record every 2 s, and at once when something changes:

`reflprobe: eye record 0x...: drawn now at A in a W x H buffer; the step's stored rectangle B (AS DRAWN / NOT AS DRAWN;
this record drew C the call before); its scale numbers ... (as expected / NOT); stored picture W x H (the buffer's size /
NOT); camera cut, transforms reset, read-only, temporal: history USED / not used; columns inside the stored bounds N %;
calls in 2 s; so far: not-as-drawn, rectangle changed between calls, corrected`

What each outcome means:

| the line says | meaning | then |
| --- | --- | --- |
| right eye: stored rectangle NOT AS DRAWN, or "rectangle changed between calls" counts up | (b): something else draws with the right eye's record | switch value 2 corrects it at the read; the picture should clear at 58 % |
| right eye: read-only 1 all the time, stored picture never changes size | (c): the record is frozen | make it writable or share the left eye's values: a new small patch |
| right eye drawn at 3072.. (full size) in a small buffer | (a) | the view's rectangle is wrong before this step: look at who sets it for the second view |
| both eyes AS DRAWN, scaled, history USED, 100 % inside | the blend step is innocent | the fault is in the picture it is handed (the resolve or tile steps before it, 0x3504590): hook that next, the same way |

Switch value 2 (a TEST): where the stored rectangle or scale numbers are not the ones this record drew with the call
before, they are written back just before the step reads them. **Which step runs last:** ours, at the read itself; the
engine's own write was at the end of the frame before. The line counts each correction and shows before and after.

Guards: the call's 5 bytes and the step's first 16 bytes must be the ones read here (another game version: one log line,
nothing touched); the call is changed in one 32-bit store; the stored picture's "describe yourself" function is called
only when its address lies inside the game's own code; every read of the game's memory is fault-proof. `[compile-verified]`,
never run.

**The test (real headset, because the fault does not show on the pretend one; `GATE: VR USER`, or `VR CLAUDE` for the
numbers alone):** put `1` in `sh2vr_reflprobe.txt`, make an empty `sh2vr_lumenrefl.txt` beside it (b100: the tuning
table then asks for the Lumen reflections ON; without the file it puts them off again at its next check), put a `#` in
front of `r.Lumen.Reflections.Allow 0` in `sh2vr_devcvars.txt`, start, load into play, read the two `reflprobe:` lines.
After the run: both files out, the `#` away again.

### The two loose ends

- **Why `DownsampleFactor` reads 1 where tuning.cpp asks for 2** `[inferred-static]`: the game has its own stand-in
  setting, `r.Lumen.Reflections.DownsampleFactorProxy` ("Proxy sink for r.Lumen.Reflections.DownsampleFactor"), and an
  `r.Lumen.Reflections.DownsampleFactorAllowOverride`. Its upscaler-settings function (0x1218FA0, called from the
  settings applier at 0x1202330) looks both up next to the DLSS quality modes: the game writes the real setting itself
  whenever it applies the upscaler settings, after our table. What to try when the Lumen reflections are back on:
  `r.Lumen.Reflections.DownsampleFactorAllowOverride 1` in the table (untried; the exact rule inside the function was
  not read to the end). The same pair exists for `r.Lumen.ScreenProbeGather.DownsampleFactorProxy`.
- **Why `MaxRoughnessToTrace` reads 0.4** `[hypothesis]`: the exe has a property pair `MaxRoughnessToTrace` /
  `bOverride_MaxRoughnessToTrace` (a per-area settings block of the game's own) and a large function (0xDE7C70) that
  names both this setting and `DownsampleFactor`: the game most likely writes it from the area's settings every time it
  applies them. Fits the 2026-11-13 finding that the engine "does not keep" our value.
- **Why the menu clears after 3 minutes:** not answered at the desk. The probe's line carries the three flags that
  decide it (camera cut, transforms reset, read-only): one start left at the menu for 4 minutes with the probe on shows
  which one changes at the moment it clears.

## 2. The view through the wall [ID SH2-071]: tonight's moves were squeezes, and they rode the head as before

`run3-log.txt`, 17:30 to 17:38 `[measured from the log]`:

- **No vault ran at all** ("James began a vault": 0 in the whole run). Seven **squeezes**: six in a row at the gap at
  about -7911, 30864 (17:30:08 to 17:30:32, back and forth) and one at 17:33:07.
- The press at the vault obstacle at 17:33:12 started a real cutscene (the game's flag, its own camera with a 37 to 51
  degree view, 4 s): the flat screen and the real camera came on, as built. Not a vault.
- The ride itself is the same as the night before: over each squeeze the game's camera was 0.0 to 2.7 cm from the place
  between James's eyes it was sent to (last night's squeezes: 0.0 to 4.0 cm); body hidden, read back 0; the hand-back 3
  to 5 cm.

So the log shows nothing that changed in the move between "worked perfectly" and "through the wall". What the log does
NOT carry is where the head stood in the room: in a move the view is the place between James's eyes PLUS the head's
distance from the room's centre point, and in a squeeze the wall is a hand's width from his face. `[hypothesis]` after an
hour of leaning about for the double-picture tests, Tefa's head was 20 to 30 cm off the centre point, to the left.

b099 measures it: one line when a vault, squeeze, crawl or climb begins,
`traversalview: squeeze begins with the head N cm from the room's centre point on the level (...)`. If it reads 15 cm or
more on the tries that go through the wall and near 0 on the clean ones, the cure is to take that distance out for the
length of the move (and give it back at the end): a small change, to build once the number is seen. `[compile-verified]`

## 3. The weaker-PC option [ID SH2-070]

The launcher has no window, so there is no box to tick yet: it is a remembered option.

- `SH2VR.exe --weaker-pc on` / `off`: remembered in the launcher's own folder (`weaker-pc.txt`), written into the
  profile's `sh2vr_lessdraw.txt` (2 or 1) at once and before every start; given alone it only sets it and exits.
  `status` says which it is. Never chosen = the switch file is left alone (a test value put there by hand stays).
- The switch file goes into the install record, so `uninstall` takes it out; a file already there that is not ours is
  backed up first (`write_setting_file` in install.cpp).
- Each write is read back and the line says before and after.
- Files: `launcher/src/weakerpc.h`, `weakerpc.cpp`, `weakerpc_text.h`, `tests/weakerpc_test.cpp`. Tried in a throw-away
  test folder (`--test-root`): never chosen, on, on again (no second write), off, a wrong word, status, uninstall: all as
  written above `[verified-numerically; the plugin's side of the file is b079's, worn]`.
- A real settings window with tick boxes is a design decision for Tefa (asked in the write-up).

## 4. The start script turned round

`recon/2026-12-09f-first-person/launch.py`: no word = the REAL headset; `sim` = the pretend one; `headset` still taken;
anything else is refused. Its first line says which, in capitals. The two scripts that call it for unattended runs
(`2026-12-10g-decal-hide/start.py`, `2026-12-10i-cores-test-2/start2.py`) now pass `sim`. Any older prompt that says
"launch.py" for a pretend-headset run must now say `launch.py sim`.

## 5. b099 and b100

b099 = b098 + `reflprobe.cpp` (off) + the head-distance line. Built 18:24, saved as `reflections/v0.1.0-b099`.
b100 = b099 + `sh2vr_lumenrefl.txt` (tuning.cpp: with that file in the profile the table asks for
`r.Lumen.Reflections.Allow 1`; looked for at every check, so it flips live; also what the power-line stand-in SH2-065
needs). Built 18:27, **installed** (backup `_backup-2026-12-18-1827-before-sh2vr-deploy`), saved as
`reflections/v0.1.0-b100`. With no switch files b100 behaves as b098. Unworn, never run. `[compile-verified]`
The launcher's change is in the source and built in the /pd root only; the copy the scripts start is built in the live
root at the next session there (pull, then its cmake build).

Sources: https://issues.unrealengine.com/issue/UE-220474 ,
https://forums.unrealengine.com/t/lumen-reflections-glitching-in-stereo-rendering-right-eye/2670911 ,
https://forums.unrealengine.com/t/vr-templete-lumen-reflection-does-not-work-in-the-right-eye/2270524
