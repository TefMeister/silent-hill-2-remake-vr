# 2026-12-26 (reader): the crash of b199 at the opening cutscene's first camera cut: what runs there, the suspects, the switches

Read only: our source in `dev-archive/native/src`, `git diff d89b0b0 HEAD` (d89b0b0 = the b195 commit), the three logs in
`dev-archive/recon/2026-12-26-oblivion-parts/`, note `2026-11-12c` and the reader file of 2026-11-12. Nothing run, no disassembly, no
game. Tags: **[read]** = read in a file; **[inferred]** = my conclusion from those, not checked.

## 0. The short answer

**The comparison "b195 clean, b199 crashed" has two differences that are not the build's new parts, and one that is.** All three
are visible in the logs:

1. **The path taken at the camera cut changed (b198).** The crash runs log `camera cut ... : BLACK NOW, the flat screen follows`; the
   clean b195 run logs `camera cut ... : THE LAST GAMEPLAY FRAME HELD` with `cutfreeze: ... view handed back to James made` [read: all
   three logs]. Cause: `sh2vr_cutlastframe.txt` holds "2"; up to b197 any number meant "pin the view on the last gameplay frame and
   hand the view back to James inside the handler"; since b198 "2" means "black at once", so the view stays with the cutscene's
   camera in that tick (`cutevents.cpp` line 76) [read]. **That is the state of the November builds, where this very address
   (+4C60C37 <- +49DABDD <- +4AD784A) crashed at the cutscene's first frame about every other start** (note 2026-11-12c: 2 of 2 on
   b007, 2 of 3 on b008, two test builds; reading 0x7 / 0x60000000f then, 0xffffffff0000000b / 0x80000000f now: the same kind of value,
   two small numbers where a pointer should be) [read]. The freeze came with b122 (2026-12-19/20) and the December crash list has no
   crash at this address [read: note 2026-12-25b]. So the freeze may have been hiding a crash that was never cured [inferred].
2. **The key came later in the crash runs.** `newgame.py` presses Enter every 6 s. Clean run: the cut 2 s after the load screen
   came. Crash runs: 9 s after [read: 01:03:10 -> 01:03:12; 00:47:46 -> 00:47:55; 00:50:11 -> 00:50:20]. In between, at +4 s
   (`WARM_AFTER_S = 4.0`, `newgun_impl.h`), `newgun.cpp` made its three guns: two `WeaponPistol_BP_C` and one
   `WeaponShotgun_Alt_D_BP_C` spawned by us into the level, classes loaded by us, kept hidden [read]. **In both crash runs the three
   guns existed when the cutscene began; in the clean run they were made 2 s after the cut** [read]. This is not new in b196-b199,
   but it differs between the runs. Our guns have tripped the game's own code before (the dodge crash, cured by giving them a name,
   b189) [read: git log].
3. The new parts of b196-b199 proper: see section 2.

So one clean b195 start does not show that b196-b199 broke something: b195 was also the only run with the view handed back to James
and the only run without our guns at the cut. In November single runs of this crash misled us the same way (the CORRECTION in
2026-11-12c) [read].

## 1. What of b196-b199 runs between the load screen and the first camera cut, and in the tick of the cut

Threads: `on_pre_engine_tick` is UEVR's wrapper round the game's own tick, on the game thread, BEFORE the game's tick [read:
plugin.cpp; the reader file of 2026-11-12]. The cutscene player's event hooks run on the game thread INSIDE the game's tick [read:
cutevents.cpp's own comment]. `on_pre_calculate_stereo_view_offset` runs when a view is set up for drawing, on the game thread
[inferred, cutfade.cpp's comment: called from the view's projection at exe+4C52AD1]. `on_present` is the presenting thread;
`on_xinput_get_state` the pad's thread.

**Every frame of the 9 s, in `on_pre_engine_tick`, in this order** [read: plugin.cpp]:

| Step | New in | What it does in those frames |
| --- | --- | --- |
| `volumeguard::tick` | b196 | first frame of the run: writes 4 bytes of the call at exe+0x2AD1F1D (logged "standing at"). After that only reads a counter once a second. No "manager was missing" line in either crash log |
| `cutscreen::frame_begin` (cutfade.cpp) | b198 | no timed fade under way: sets this frame's wish to "none", nothing else |
| `moveweapon::tick` | b197 | no vault or squeeze: returns after two flag reads. No "moveweapon:" line in the crash logs |
| `loadblack::tick` | b196 | every 0.1 s `loadscreen::up()`: finds the load screen's class, walks its widgets, calls `IsInViewport` and `IsVisible` on each. **Every frame while the load screen is up: `cutscreen::black_now()` = `SetManualCameraFade(1, our marked colour, false)` on the camera manager through ProcessEvent.** The camera manager is fetched fresh each time (player controller -> `PlayerCameraManager` -> `ue::alive`), never kept. Once: `find()` reads the manager's memory for the mark (the "0x2DC" line) |
| `hitchlog::tick` | b196 | off: `sh2vr_hitchlog.txt` is not there (no "hitchlog:" line in the logs), so nothing is hooked and nothing counted |
| `cutscreen::tick` | changed b198 | not flat, fade idle: as before. `skip_dim` (cutskip.cpp) returns at once while not flat |
| `placelog::line`, once a second | changed b196 | **new: calls `GetActorBounds` on up to `PLACELOG_MAX_VOLUMES` post-process volumes and reads `bUnbound`.** In b195 the old call (`EncompassesPoint`) was refused every time, so NOTHING was called on the volumes (clean log: "call refused: EncompassesPoint", volumes "none"). In the crash logs it lists volumes, among them objects that live inside the cutscene's own sequence asset (`.../C001_GO_Lights.C001_GO_Lights.MovieScene_0.PostProcessVolume_1`) |
| `shadows::tick`, once a second | changed b197 | asks `gun::held()` (new: `FindSubcomponentByClass` on James's `Combat` part through ProcessEvent) instead of `gun::equipped()`. Nothing in hand: nothing more |
| `lightfresh` | moved b196 | the same load-screen question as before, now through `loadscreen.cpp` (code moved, not changed) |

**At each view (twice a frame), `cutscreen::on_pre_view` -> `fade_at_view()` (b198):** while loadblack's black is wished it fetches the
camera manager fresh, READS 20 bytes at 0x2DC and 4 bytes at 0x33F0 of it, and only if the fade there is not ours calls
`SetManualCameraFade` again, from inside the view set-up [read].

**In the tick of the camera cut** [read: cutevents.cpp, the crash logs]:
1. `on_pre_engine_tick` as above (loadblack still black: the load screen had not gone; no "the load screen went away" line).
2. Inside the game's tick, the pre-hook of `ACutscenePlayer::OnLevelSequenceCameraCut`: reads the camera from the frame's
   parameters, `GetOwner` on it, then, new since b198 with "2" in the file: `new_cutscene()` (our own variables only) and
   `manual_black()` = `SetManualCameraFade` **called from inside the hooked handler**. The log line "BLACK NOW" proves it returned
   true. The game's own handler then runs. No post-hook work (only for the freeze).
3. The pre-hook of `OnLevelSequencePlay`: logs "play", nothing else (not flat).
4. No line of ours after that. The next `on_pre_engine_tick` would have set `Fade::StartBlack` and called `pause_sequence()`; no
   trace of it. So the game died in the same game tick as the two events, after our hooks had returned (the crash stack has no
   frame of ours and none of ProcessEvent) [inferred; if the log's last lines can be lost at a crash this is weaker].

## 2. What could leave the engine with a bad pointer

| Thing asked about | Finding |
| --- | --- |
| A kept camera manager pointer | **No.** `camera_manager()` in cutfade.cpp and the lines in loadblack.cpp fetch it fresh and check `ue::alive` each call [read] |
| A kept widget pointer | **No** in this window: `loadscreen::up()` walks the class's objects anew each look; cutskip's kept list is only filled and used while flat [read] |
| Raw memory WRITES at 0x2DC / 0x33F0 | **There are none.** cutfade.cpp only reads there (`memcpy` out); every change goes through `SetManualCameraFade` / `StartCameraFade` [read]. One weakness: the 0x33F0 read is guarded by the size of the manager seen FIRST (13392 bytes); a later manager of a smaller class would be read past its end. A read, so at worst a fault in OUR module, not at exe+4C60C37 [inferred] |
| A UFunction called from the view callback | **Yes, new in b198:** `fade_at_view()` may call `SetManualCameraFade` from `on_pre_calculate_stereo_view_offset`, only when somebody else changed the fade since our tick. Whether it fired in these runs is not logged before a hold ends |
| A UFunction called from inside a ProcessEvent hook | **Yes:** `manual_black()` inside the camera-cut pre-hook. Not new as such (b195's freeze called `SetViewTargetWithBlend`, `SetAbsolute`, `K2_SetWorldLocationAndRotation` in the same hook and lived), but this exact call at this exact moment is what the crash runs did and the clean run did not |
| A material or mesh pointer kept | Nothing new in b196-b199 keeps one for this window: moveweapon keeps a mesh only during a move; shadows.cpp's change is which weapon is asked for. Old state that is the same in all three runs: James's head slots hold our invisible material at the cut ("body fix" before the cut in all three logs) [read]. `settings_cutscene.h` (lines 111-118) records that November's crash was the game building an animated copy of a material of James's at a cutscene's start while ours sat in the eyeball slot [read]; whether other slots are safe "is not known" there |
| volumeguard's bytes | The pattern matched (the log line is only printed after the compare) and the stub is transparent when there is a manager: `test rcx,rcx; jz; mov rax, real; jmp rax`, no register but rax touched [read]. With NO manager it returns 0 or 1 in rax, and the caller does `test rax,rax; setne dl`: the real function returns a POINTER there. **If the code after that compare ever uses rax as the volume, a remembered "1" is a bad pointer** [inferred, not checked: the bytes after `cmp dl,[rbx+0x61]` are not in our source]. It would fault near address 1, not at the values seen, and that caller is a component's tick, not the three-frame stack of this crash. Unlikely here |
| hitchlog's device-table hooks | Not installed: they are put in only when `sh2vr_hitchlog.txt` exists (`hitchlog.cpp` lines 105-113), and the logs have no "hitchlog:" line [read] |

## 3. The suspects, most likely first, one start each

The key's timing has to be held the same in every test, or the test says nothing: **press at a fixed time after "loadblack: the load
screen is up" / "lightfresh: the load screen is up", e.g. always 7 s (guns made) or always 2 s (no guns yet).**

| # | Suspect | Why | Off switch (profile folder) | What each outcome means |
| --- | --- | --- | --- | --- |
| 1 | **b198's new meaning of "2": no hand-back of the view at the cut** (the November crash, no longer hidden) | the one thing that differs IN the tick of the crash; same address, same kind of bad value as November | **write `1` into `sh2vr_cutlastframe.txt`** (the freeze again, with the world paused; b195 ran "2" = freeze without the pause, which b199 can no longer do: there is NO switch for exactly b195's behaviour) | clean several times = the freeze was the cure all along, and "black at once" needs the view handed back to James for that tick, or the cause found |
| 2 | **Our `SetManualCameraFade` from inside the camera-cut handler** (as opposed to the view staying with the cutscene camera) | separates the two halves of suspect 1 | **`sh2vr_nofade.txt`** present: `fade_wanted()` is false, the hook does nothing at all at the cut (no freeze, no black); the view stays with the cutscene camera | still crashes = it is not our call, it is the game's first cutscene frame in VR as in November. Clean = our call inside the handler |
| 3 | **Our three guns already in the level when the cutscene begins** (the late key) | differs between the runs, not between the builds | no file switch. Two ways: press the key 2 s after the load screen (before +4 s), or take the guns' saved state away so none is "owned" (log: "newgun: state: owned 1"). `keep 0` in `sh2vr_newgun.txt` also stops the pre-making, but since b196 a line left in that file before the start is not run | b199 clean with an early key and crashing with a late one = the guns (or anything else that happens in those 7 s) |
| 4 | **loadblack: the world black through the whole load, still black at the cut, and the put-back at every view** | new in b196/b198, active for all 9 s and in the crash tick | **`sh2vr_noloadblack.txt`** (read when a load screen comes). With it the wish is "none", so `fade_at_view` does nothing either | clean = the held fade or the call from the view callback |
| 5 | **placelog now really calling `GetActorBounds` on post-process volumes**, among them ones inside the cutscene's sequence asset | new in b196, once a second during the load; in b195 the call was refused, so this is first-time behaviour | **take `sh2vr_placelog.txt` away** (present = on) | clean = that call; it is a dev-only logger, so cheap to drop |
| 6 | volumeguard | installed in every b196+ run; see section 2 | **`sh2vr_novolumeguard.txt`** (at the start) | cheap to rule out; expected to change nothing |
| 7 | b197: `shadows.cpp` asking `gun::held()`, moveweapon, traversalview, twohand | idle here: no weapon in hand, no move | `sh2vr_nomoveweapon.txt` for moveweapon only. **NO switch** for the `gun::held()` call in shadows.cpp, nor for twohand's and newgun's small changes | - |
| 8 | b199's end colour, cutskip, the end-of-cutscene changes | never reached: they act while flat or at a cutscene's end | `sh2vr_cutblack.txt` only changes the END colour; `sh2vr_nocutpause.txt` only the sequence pause in the NEXT tick. Neither can matter for a crash in the tick of the first cut | - |

**Suspects with no switch:** `fade_at_view` on its own (it follows whoever wished a black: off only through 2 or 4);
`cutscreen::frame_begin`; the `gun::held()` call of b197; the pre-making of the guns; b195's exact "2" behaviour.

**Suggested order of starts** (b199, key always at the same late moment so the guns are there): (a) `1` in `sh2vr_cutlastframe.txt`;
(b) "2" back, `sh2vr_nofade.txt`; (c) both removed, early key (2 s); then (d) `sh2vr_noloadblack.txt`, (e) placelog off, (f)
`sh2vr_novolumeguard.txt`. And one start of **b195 with the late key**: if b195 crashes too, nothing of b196-b199 is needed to
explain it. Each of these wants more than one start: in November this crash came about every other time.

## 4. The two crash logs against the clean b195 log, up to the cut

Compared: every `[sh2vr]` line up to the first "camera cut", numbers blanked [read].

**In both crash logs, not in the clean one:**
- `volumeguard: standing at exe + 0x2AD1F1D ...` (b196).
- `loadblack: the load screen is up (the player is there): the world goes black`, `loadblack: black set (the camera's amount cannot be
  read by name)`, `cutfade: the camera's fade stands at 0x2DC of its manager (13392 bytes long)` (b196, b198).
- **The whole gun pre-making block, 4 s after the load screen and 5 s before the cut:** `ue: load_class ...WeaponPistol_BP_C`, `newgun:
  spawn: the class of the game's Pistol was not in memory: loaded by us`, `newgun: spawned WeaponPistol_BP_C ... (the revolver)`, the
  23 `gunparts: mesh ...` lines, `... made ready and kept hidden` for the revolver, the sawn-off and the tommy gun. The clean log has
  the same block, but at 01:03:14, 2 s AFTER its cut at 01:03:12.
- `place: the post-process volumes around the camera are now: /Game/Game/Cinematics/C001_Parking_Toilet/Sub/C001_GO_Lights...` and the
  main menu's volumes. The clean log only ever says "none".
- `alive: ... arms made, finger poses on 2 hand(s) ... paused yes` (only because 9 s passed).
- The camera cut line ends `: BLACK NOW, the flat screen follows`.

**In the clean log, in neither crash log:**
- `cutfreeze: the view pinned on the last gameplay frame ...; camera part cut loose made, view handed back to James made` and
  `cutfreeze: the eye held ...`, and the cut line ends `: THE LAST GAMEPLAY FRAME HELD`.
- `call refused: EncompassesPoint: no such function on this object's class` (b195's place logger, cured in b196).
- `lightfresh: at this load ... widget(s)` (the same list is printed by `loadscreen:` in b199).
- Four `doorpush: no usable box ...` lines and differently ordered `cost:` lines (timing only).

**The same in all three:** James's head slots made invisible before the cut ("shadows: body fix 1"), the shadow body made, the arms
hidden, DLSS on (`dlssprobe: standing in the game's DLSS calls`), both eyes on one blocking map, the event hooks set.

**The times:** load screen to cut 8.5 s and 8.5 s in the crash runs, 2.0 s in the clean run; in the crash runs the load screen was
still up at the cut (no "went away" line), in the clean run it went 2 s after the cut.

## 5. Not known

- What the functions at exe+4C60A6F (the crash), +49DABB5 and the piece of the tick at +4AD77A2 are: never disassembled (not allowed
  in this job). The crash function sits 0xE000 bytes behind the view code cutfade.cpp names (exe+4C52AD1), which suggests the same
  part of the engine (the local player's view) but proves nothing [inferred, weak].
- Whether `fade_at_view` ever had to put the black back during these loads.
- Whether a crash can cut off the log's last lines; if it can, "died in the tick of the cut" is "died within a frame or two of it".
