# 2026-12-19, reader (static, nothing launched): b122's last-gameplay-frame freeze, what the log should say, bugs seen at the desk, a button-press cutscene near a named save

For the /lm on [ID SH2-081]. Read: `dev-archive/native/src/cutscreen.cpp` (b122, commit d698eaf), `firstperson.cpp`,
`traversalview.cpp`, `settings.h` 485-560, `plugin.cpp` tick order, note 2026-12-19k sections 1-3 and 8, the b120 live
lines in `dev-archive/recon/2026-12-19k-b120-cutscene-start-wire-test/`, `cutwatch.py`, the pack's `libs/ui.lua` and
`data/ui_parameters.json`, the named-save library's `about.json` files, and Tefa's run logs of 2026-12-18 (D:\claude video
game stuff\logs\silent-hill-2-remake-vr\, the 00:44 run and run3). Everything below is `[inferred-static]` unless tagged.

## 1. The expected order of lines, a good b122 freeze (empty `sh2vr_cutlastframe.txt` = mode 1, world paused)

Preconditions in the profile: no `sh2vr_nofade.txt` (fade_wanted false = no freeze, line 255), no `sh2vr_flat.txt`
(dev_forced, line 423). The hook only freezes a cut to a camera that is not James's while the flat screen is off.

Tick T (the cut; inside the game's Play() call: in b120 live the "camera cut" line came BEFORE "play", same ms
`[measured, b120 log]`):

1. cutscreen.cpp:366 (inside the camera-cut pre-hook, so BEFORE the cutevent line)
   `cutfreeze: the view pinned on the last gameplay frame at X Y Z (pitch P yaw Y; James now N cm away across the ground: more than a step = the cutscene moved him); camera part cut loose made, view handed back to James made`
2. cutscreen.cpp:443 (+ extra from 421/427)
   `cutevent: T s, camera cut (SHCutscenePlayer ...) to SHCineCameraActor ...: THE LAST GAMEPLAY FRAME HELD, a fade to black over it follows | the game's flag 0 | ours 0`
3. ONLY if the game's handler re-took the view, cutscreen.cpp:456
   `cutfreeze: the game's own camera-cut handler gave the view to <name>: back to James (made|REFUSED)`
4. cutscreen.cpp:443 `cutevent: T s, play (SHCutscenePlayer ...) | the game's flag 0 | ours 0`

Tick T+1 (about one frame later):

5. cutscreen.cpp:495 `cutevent: T s, the sequence frozen on its first frame while the flat screen comes on`
6. cutscreen.cpp:538 `cutfreeze: the world paused (made)`  (mode 2: no such line at all)
7. cutscreen.cpp:443 `cutevent: ..., pause (SHCutscenePlayer ...)`: in b120 this came ~3 ms AFTER line 5 (the pause event
   is delivered later in the frame). With the world paused it may come only after line 8 `[hypothesis]`; not a fault.

No lines during the freeze (0.2 s clear, then 0.6 s fade by SetManualCameraFade, every frame; the 0.1 s look is skipped).

At g_fz_t >= 0.8 s (same tick, in this order):

8. cutscreen.cpp:375 `cutfreeze: the world on again (made)`  (mode 2: absent)
9. cutscreen.cpp:384 `cutfreeze: 0.80 s, the freeze ended (in black); the camera part back on its arm, the view to the cutscene's camera`
10. maybe a `cuttrace:` line (only printed for the interaction kind, where the game's flag is already 1)
11. cutscreen.cpp:267 `cutscreen: cutscene began, flat screen going on` (same tick: StartBlack -> switch_now at once)
12. next look: `watch: the menu layer changed: flat screen false -> true ... (our cutscene screen at work)`

Then b120's way, unchanged:

13. ~1.5 s after the writer thread finished (hold = 1.5 s because the sequence is held), cutscreen.cpp:618
    `cutscreen: the switch is done, fading back in after 1.5x s of black since the switch (the game's camera fade, James's head shown)`
14. cutscreen.cpp:443 `cutevent: ..., play (...) | the game's flag 0 | ours 1` (fires inside our Play call, so before 15)
15. cutscreen.cpp:507 `cutevent: ..., the sequence plays on`
16. `cuttrace: +0.00 s since the flag became 1 | ... the view held by SHCineCameraActor_... | ... ours 1 ...`

Clock: cut -> 5: one frame; cut -> 8/9: 0.80-0.82 s + one frame; 9 -> 11: same ms; 11 -> 13: ~1.5-1.6 s; 13 -> 15: same ms;
fade-in 0.4 s. Cut to picture fully back ~2.7-2.8 s (b120: fade-in began 1.54 s after the cut).

### The failure signatures

| what went wrong | the line |
| --- | --- |
| the game's handler re-took the view | line 3 (`camera-cut handler gave the view to ...`); REFUSED = it stays the cutscene's |
| something ELSE re-took it on tick T (the play handler, an actor tick) | **no line at all** (see bug 1); only a picture shows it |
| James moved on the cut | line 1's `James now N cm`; compare with a plain-play reading (in first person the camera sits ~40 cm from James's middle sideways, b079's comment `[hypothesis]`); > ~100 cm = moved. Whether the cut tick's own move is in it is not known |
| last frame unreadable | :355 `cutfreeze: the last frame's camera or James's camera part could not be read: black at once instead`, then line 2 with `BLACK NOW, the flat screen follows` (b120) |
| pin refused | line 1 with `cut loose REFUSED` or `view handed back to James REFUSED`, then `BLACK NOW` (b120) |
| world pause refused | :538 `cutfreeze: the world paused (REFUSED: it moves on)`; no "world on again" line later |
| sequence not paused | :493 `cutevent: the sequence could not be paused (it plays on in the black)` |
| camera part not restored | **no line can say it**: :384 always prints "back on its arm" (results unread). The sign is visual: after the cutscene the view stays at the old spot / not at James's head |
| view to the cutscene's camera refused | :384 `..., the view to the cutscene's camera REFUSED (the camera is gone?)` |
| 3 s guard fired | :384 with `3.00 s, the freeze ended (in black)`. **Cannot happen in b122** (bug 4) |
| stop / skip during the freeze | `cutevent: ..., stop (...) | ... | ours 0` (no BLACK NOW: not flat) [+ `finished`], then `cutfreeze: the world on again`, then `cutfreeze: 0.xx s, the freeze ended (GIVEN UP or the cutscene stopped); the camera part back on its arm` (no view clause), a 0.4 s fade in, no cutscreen line. In mode 1 the paused world probably cannot take a skip at all `[hypothesis]` |
| the interaction cutscene is not a CutscenePlayer | no `cutevent: camera cut` line; b118's path: `cutscreen: fading to black before the flat screen goes on` |

## 2. Bugs and gaps seen at the desk

1. **Only the camera-cut handler is guarded.** on_event_post (449-457) acts only on event 0, and only while g_ev_freeze is
   true (tick T). b120's live order shows `play` right after the cut in the same tick, through the game's
   OnLevelSequencePlay handler; if that handler (or any actor ticking later in tick T) sets the view target, the end-of-T
   camera update caches the cutscene camera, and in mode 1 the paused world never updates the cache again: the whole
   0.8 s freeze would show the cutscene's first frame, silently. In mode 2 any later re-take during the freeze is also
   uncaught (firstperson only hands back SHCameraAnimationExecutive). Fix: post-hook on play too; and in the Freeze
   branch each frame, if GetViewTarget != pawn, view_to(pawn) + one line.
2. **No proof-of-effect line** (PROTOCOL §11). Add on the first Freeze tick: view target name + GetCameraLocation's
   distance from the pinned spot ("the drawn view is N cm from the pin, held by X").
3. **freeze_end claims, never measures** (376-385): SetAbsolute/K2_SetRelative results ignored, and if the part died
   it is skipped silently. Read back IsUsingAbsoluteLocation and the part's distance from James (traversalview's
   hand-back line is the model).
4. **The 3 s guard is dead code.** a = (t-0.2)/0.6 reaches 1 at t = 0.8, so line 551 always exits at 0.8 s; and it runs on
   the same tick clock it would guard. A real guard needs wall time (GetTickCount64).
5. **Mid-move freeze breaks the camera part.** During a traversal ride the part is already absolute and
   RelativeLocation holds a WORLD place; freeze_begin saves that as g_fz_rel and freeze_end ties it back with it
   (b074/b089's far-off frame), while traversalview's ride_frame rewrites the part's place every frame anyway. Refuse the
   freeze (b120 black) while traversalview::in_traversal() or riding.
6. **The world can stay paused.** world_pause(false) uses the pawn as context; with no pawn (a level change right after
   the cut) it fails, g_fz_world_paused is cleared anyway (375), never retried. Use the controller as context and keep
   the flag until it succeeds.
7. **The StartBlack give-up clock starts inflated.** The look is skipped during the freeze but g_since keeps counting, so
   at freeze end `looked` ~0.8-0.9 s is added to g_fade_t (592): if the flat screen does not come on, the 1.5 s give-up
   fires ~0.7 s after the freeze. Harmless on the good path; reset g_since at freeze end.
8. **A second freeze can start in StartBlack/ToBlack** (423 checks g_ev_start_black, g_ev_freeze, Freeze, but not
   g_fade): e.g. with `sh2vr_nocutpause.txt` the sequence cuts again before the flat screen is on -> a "freeze" on a
   cutscene frame. Require g_fade == Idle.
9. **Log caps per game run:** fz_say 40, cutscreen's g_said 40 (shared with every cutscreen line). ~5 cutfreeze lines per
   freeze -> about 8 freezes, and a long run loses b120's lines too. Start a fresh game per test or raise them.
10. **Switch file:** read at every qualifying cut and again at the first freeze tick (325-334, 538), so it can be
    changed live. Empty = 1, `2` = 2, ANY other text (incl. `0`) = 1; only deleting the file turns it off. A UTF-8 BOM
    (PowerShell Out-File utf8) makes `2` read as 1.
11. The begin's failure path (368) puts back RelativeLocation but not RelativeRotation before SetAbsolute(false): one
    call's worth only, no frame drawn. Minor.
12. Not bugs but expect them: in mode 1 the pack sees "paused" (ui_parameters.json "paused": hands 3, locked UI 2,
    auto-adjust 3), so the hands/UI may change for 0.8 s; the engine pause was the trigger of the right-eye mess
    (note 2026-12-19b; cured b113/b114): check the right eye in the freeze pictures; game sounds pause for 0.8 s.
    State reset between cutscenes is fine otherwise (g_fz_* cleared in freeze_end, re-read each freeze).

## 3. For the test tools

- `cutwatch.py` prints only lines with "cutevent"/"cutscreen": add "cutfreeze" (they are in log-run.txt either way).
- Its `cut-black` picture keys on "BLACK NOW": never fires on a b122 freeze; key on "THE LAST GAMEPLAY FRAME HELD".
- Pictures in the freeze: the eyeshot trigger is polled every 0.25 s (eyeshot.cpp:172), the clear part is 0.2 s, the whole
  freeze 0.8 s, and the hold is a constexpr. "cut-frozen" (+0.3 s) lands ~0.35-0.6 s in, 25-65 % faded. Two head turns
  in one freeze are not reliably catchable: either one picture per freeze with the head turned between the last
  gameplay picture and the freeze, or a dev number in the file for the hold (e.g. `1 3` = 3 s clear; raise the guard).
- F-487 holds through the freeze: no connector questions from the cut on.

## 4. A cutscene started by a button press, near a named save `[measured from Tefa's logs; never tried from a load]`

The house window's vault spot in the town (`Obstacle_Base_Vault_BP_C_0`, level Lv_EastCity_13, a breakable glass beside
it, by Lv_MartinStreetEncounter). Pressing Quest A (the game's interact) there started a short real cutscene four times:
2026-12-18 00:48:23.8 and 00:48:48.6 (then the third press at 00:48:59 was a vault), and 17:32:50.6 (with a
`LyingFigure_CH_FW_CineA` cutscene enemy) and 17:33:12.9. Press to "cutscene began": 87 to 160 ms; each 4-5 s. In the
17:33 one the game's flag came on at the press with no cutscene camera ("a vault or an interaction"), the real camera
~0.1 s later.

- **`east-city-window-vault`** (best): Autosave EastCity_FirstEncounter_A, Tefa's save of 2026-12-18 00:48, James ~5.8 m
  from that window (x -9806, y 31141 <-> 31310). The save was written in the same minute as the two press-cutscenes, so
  whether a press from the load gives a cutscene or the vault is not known. The window needs James facing about +-90;
  on 12-18 the pretend headset could not turn him (VR Bench's right stick and the simulator's head yaw did nothing,
  note 2026-12-18b section 2). The spot needs James at it AND looking at it (RequiredViewDotProduct 0.5). Enemy street:
  arm the health watch.
- **`room-after-garage`** (SavePoint EastCity_RoomAfterGarage_M, calm save point): before the squeezes (~ -7911, 30864)
  that lead to the same window ~19 m on; an older save (2026-11-13), so the window's cutscenes should still be ahead.
- Walk-in, not a press: `town-start-big-map`, walking south, a short street cutscene at about (-2799, 40156) after ~45 s.
