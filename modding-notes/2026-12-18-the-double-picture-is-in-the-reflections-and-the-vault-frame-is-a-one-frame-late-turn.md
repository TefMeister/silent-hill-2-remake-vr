# 2026-12-18 (/ms, Fable, real headset, Tefa wearing; b088 -> b091): the double picture is in the reflections; the stray frame after a vault is the head's turn handed over one frame early

Session 00:20 to 01:30. Seven starts. Run logs: `D:\claude video game stuff\logs\silent-hill-2-remake-vr\2026-12-18-ms-double-picture-and-vault-frame\`
(run1 to run7). Tefa's clips: `D:\Quest vids\VirtualDesktop.Android-20261218-004646-0.mp4` (the glimmer on a water pipe, NOT
looked at yet) and `...-005229-0.mp4` (the stray frame, seconds 10.1 and 16.5).

## 1. The double picture [ID SH2-045]

Main menu restroom, right eye, lean back and left. All by Tefa's word, the switches read back in the log.

1. **Yesterday's "lighting reset cures it" is disproved** `[disproved 2026-12-18, n=2]`. `r.Lumen.ScreenProbeGather.ScreenTraces`
   1 -> 0 -> 1 three seconds apart: "still here". Held at 0: "still there". `...Temporal.ClearHistoryEveryFrame 1`: "still
   there, room looks the same". No pulse is built.
2. **In the main menu it goes by itself about 3 minutes after the menu comes up** `[verified-live 2026-12-18, n=3 starts]`:
   run1 the menu at 00:23:36, gone between 00:26:00 and 00:26:45 ("the double picture dissapeared right after is said
   still there, before you switched the bounce light"); run2 untouched, the menu 00:29:21, "gone" at about 00:32:15; run3
   the menu 00:34:41, "still there but now gone" at about 00:37:30. Yesterday's clear and the ones of 2026-12-05 were this
   timer. No level sequence plays in the menu (two default objects only), so it is not a sequence loop. What runs out
   after 3 minutes is NOT known.
3. **In play it does not go away**: Tefa, the same night, in the town: "flicker is still happening throughout the game, so
   it doesn't seem to go away fully within minutes from the whole game, just the main menu".
4. A camera cut asked of the game (`PlayerCameraManager.SetGameCameraCutThisFrame`, through the connector, 15 s after the
   menu): "still there" `[disproved as a cure, n=1; whether the call reaches the injector's views is not known]`.
5. **IT LIVES IN THE REFLECTIONS** `[verified-live 2026-12-18, n=1 off/on pair, inside the 3 minutes]`:
   `r.Lumen.Reflections.Allow 0` at 00:35:3x: "gone!"; back to 1 half a minute later: "back on" (the double picture back).
   Two minutes before the timer would have cleared it.
6. `r.Lumen.Reflections.Temporal 0` is NOT a usable test: pink and white sparkles and black blocks over the whole picture
   at once (Tefa's screenshot 00:36:08); back to 1, "clean again".
7. Tefa: on the pretend headset "i'm not sure if it even shows, it only seems to show up on the actual headset and then it
   is also visible on the game window on the monitor as well". So the game window can be pictured by the session while
   the real headset is on: a way to look without asking him each time. Not tried yet.

NEXT: with the real headset on (Tefa or the headset on the table), a fresh start, inside the first 3 minutes of the menu:
picture the game window, find the ghost in it, then cut the reflections apart by switches that keep them running (NOT
`Temporal 0`): `r.Lumen.Reflections.ScreenTraces` (ours holds it at 0: try 1), `r.Lumen.Reflections.RadianceCache`,
`r.Lumen.Reflections.BilateralFilter`, `r.Lumen.Reflections.ScreenSpaceReconstruction`, `r.Lumen.Reflections.DownsampleFactor`,
`r.Lumen.Reflections.Temporal.MaxFramesAccumulated`, the front-layer / translucency reflections, the fake mirror
(`FakeToiletMirror_B_C_0`, SH2-046). Ask of each: gone or not. In play the same on a puddle street.

## 2. The loading screen that never went (once)

Run3, the save loaded at 00:39:22 after the switches of section 1: `LoadingScreenWidget_BP_C` up with the pawn there, the
log `paused yes`, frames at 16 ms, for 2.5 minutes; Quest A three times and one Enter key did nothing. Closed by its own
quit. The next four starts loaded the same save without it. `[n=1]` First suspect: the live switches (the reflections off
and on, their history off and on, the camera-cut call) within the five minutes before. Log run3. On the board as a fault.

## 3. Vaults on b088 [ID SH2-008]

- The crawl 7 cm higher: Tefa, "crawl height i think looks good now".
- The hand-back: 0.1 to 8.0 cm in the last step over nine vaults (most under 2.2) `[measured, the log's own line]`.
- **New, Tefa:** "if i look left mid vault - any vault, crawl, squeeze or jump over, for a frame i see the image James body
  is facing right after the vault ends, then back to where i'm looking"; "that frame is after every vault".
  His clip, every frame tiled: ONE frame at 10.14 s and ONE at 16.54 s (sky and power lines in the middle of a view of a
  house), 6.40 s apart like the two vaults in the log (6.36 s).

### The cause, measured (b089's probe, b091's offset watch)

b089 added a probe (the game's camera place and direction, the camera part, the control direction, James's facing, the
injector's turn offset, every tick around the move's end, the glide's end and the hand-back); b091 a watch that fires in
the tick the turn offset jumps more than about 10 degrees.

`[measured 2026-12-18, real headset, n=5 vaults (1 on b089, 4 on b091)]` About 0.1 s BEFORE our "the move is over" line
(1.3 s after the vault began) the injector's turn offset jumps in one tick, and in that tick the frame just drawn still
had the game's camera at the vault's own yaw (exactly +-90.0); the camera part already reads the new yaw and the game's
camera has it one frame later:

| time | offset before -> after (y / w) | camera in the frame just drawn | camera one frame later |
| --- | --- | --- | --- |
| 01:10:48.9 (b089) | -0.344 -> 0.025 | -90.0 | -47.2 |
| 01:20:55.4 | -0.434 -> -0.076 | 90.0 | 154.5 |
| 01:21:03.6 | -0.546 -> -0.666 | 90.0 | 70.8 |
| 01:21:07.6 | -0.405 -> -0.098 | -90.0 | -52.8 |
| 01:21:11.8 | -0.218 -> -0.599 | 90.0 | 43.2 |

Reading: during a vault the game holds the view at the obstacle's own direction and the head's turn sits in the
injector's offset; at the end the turn is handed from the offset to the game's view direction, and the offset changes
one frame before the camera does. That frame is drawn with the camera at James's line and the head's turn already taken
out: "what is in front of James". The size of the stray turn is the head's turn (37 to 65 degrees here).
NOT at the hand-back of our camera part (2 to 3 s later): the probe's lines there are smooth in all vaults. The clip-to-log
timing that pointed at the hand-back was wrong by about 3 s (the clip's file name is not its first frame's time).

### Three builds, none cures it

- **b089**: the camera part's place written before it is tied to its arm again (`sh2vr_oldhandback.txt` = the b088
  order). Harmless, not the cause: Tefa "and yes it showed".
- **b090** (`main.lua`): at the first tick after `ui.isViewLocked()` ends, hand the turn over and call `recenter_view` one
  tick later. Tefa: "no, now feels like the flicker lasts just a few frames longer, but just a feeling".
- **b091**: b090's second tick put right. Tefa: "flicker still there, but it's like better somehow, like it's missing my
  head actual position by a little and not just showing me a frame of something completely different".
- **The log says b090's and b091's branch NEVER RAN**: its own line ("the view came out of a lock") 0 times in both runs
  (the pack's other prints are in the log; `movement_type` is 2, so that is not what kept it out). So `ui.isViewLocked()`
  is not what stops `recenter_view` during a vault, and on this frame b090 and b091 are b088. `[measured]` Tefa's two
  impressions are not explained by the code; he called the first "just a feeling".
- In steady state the offset is NOT zero (-0.27 to -0.35 while standing), so `recenter_view` is not "offset to zero"; my
  model of what the pack's block does each tick was wrong in that too.

NEXT (desk work, no game): find who hands the turn over at a move's end. Candidates: the game's own traversal releasing the
view direction while the pack's `OverrideControlRotation` has gone on every tick; `View:OverrideControlRotation` taking
effect only when the move lets go; the injector's own aim / roomscale handling. Read `main.lua` around the every-tick block
(3790-3820), `libs/input.lua`, `libs/pawn.lua`, `libs/body_yaw.lua` for `recenter`, `OverrideControlRotation`,
`ResetView`; then the cure is the same idea as b090, placed where the hand-over really is: the offset must change in the
frame the camera turns, not one before. The proof is the offset watch's line: "the camera (the frame just drawn)" must
show the NEW yaw in the tick the offset jumps. b091's inert Lua branch comes out or is moved there.

## 4. Seen and not looked at

- The glimmer: "the shining around some objects in game, like the water pipe here for instance, has that glimmer on it,
  where it should just be a water pipe" (the first clip). Possibly the reflections again `[hypothesis, the clip not read]`.
- Ideas kept on Tefa's word: SH2-063 ("they don't stretch"), SH2-065 ("puddles don't show power lines").
