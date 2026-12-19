# 2026-12-19, /lm background reader: what switches VR back on after a cutscene, and why it is late and messy [ID SH2-078] (F-486)

Read only: our C++ (`dev-archive/native/src`), the pack's Lua (`mod/UnrealVRMod/SHProto-Win64-Shipping/scripts`), the
notes, and the two kept logs that hold a cutscene switch (`logs-kept/log-2026-12-18-192717.txt`, `...-194424.txt`, the
injector's profile folder). The game was not touched. **No kept log holds a cutscene from 2026-12-19**, so Tefa's
"a few seconds" is not measured here; the timings below are from 2026-12-18's three short cutscenes.

## 1. Who decides, and what it waits for

There are **two separate cutscene switches**, and they do not wait for the same thing.

### A. Ours: the flat screen (`cutscreen.cpp`), the thing that makes it "2D"

- Every 0.1 s (`CUTSCENE_CHECK_S`, settings.h:485) it asks the game `SHCharacterStatics::IsCharacterInCutscene(pawn)`
  (`in_cutscene()`, called at cutscreen.cpp:167). True: `VR_2DScreenMode` on, plus `realcam` (the game camera's own angle, one
  picture for both eyes). `[inferred-static]`
- When the flag goes false it does NOT switch back at once: since b075 it **waits for the game's camera to come to
  rest near James** (cutscreen.cpp:178-180, `camera_at_rest()` at 140-157): two looks in a row moving under 2 cm
  against James AND (within 80 cm of him sideways, or 40 cm nearer than at the cutscene's end), **or 2 s have passed**
  (`CUTSCENE_SETTLE_MAX_S = 2.0`, settings.h:489). Then a thread of ours turns realcam off, `VR_2DScreenMode` off,
  and puts the screen's place back (`write()`, cutscreen.cpp:64-80, called at 200). `[inferred-static]`
- So it waits for **a flag, then a camera-position guess, then a timer cap**. It does not wait for any event of the
  cutscene itself.
- Measured: on 2026-12-18 the wait ended 0.4 / 0.5 / 0.4 s after the flag, each time with the camera still
  139 to 158 cm from James, through the "40 cm nearer" branch `[verified-live 2026-12-18, n=3, the log's "came to
  rest" lines]`. On b078 (2026-12-10) it ran the full 2 s because the nearness never read true in the headset
  (note 2026-12-10, table row "After a cutscene") `[reported]`.

### B. The pack's: its "cutscene state" (`main.lua` on_pre_engine_tick, lines 3695-3736; this part does run, note 18b)

- Several writers set one override (`uevrUtils.setIsInCutsceneOverride`):
  - the same game flag (3700-3713);
  - the pawn's `GetGameplayInputMode() == 1` (3719-3727);
  - pushing (3730-3743);
  - traversal (3873-3881, in the 0.2 s timer). That timer sits below line 3755, where main.lua stops loading
    (note 18b), so this writer is dead.
- In that state:
  - `on_cutscene_change(true)` (main.lua:783-787): the game's own arm bones shown, the head shown, melee off;
  - `ui_parameters.json` "cutscene": VR hands off (3), input off (3), remap off (3), UI locked to the head (2).
  - So in that state **James holds the gun with the flat game's own arms** `[inferred-static]`.
- ⚠️ **A likely re-entry after every cutscene:** when the flag drops, main.lua:3708 sets
  `status.currentGameplayInputMode = 0`. In the same tick, 3720-3726 compares that 0 with the pawn's real input
  mode. If the game still reports 1 for a moment after the cutscene, the code sees a "change" and **turns the pack's
  cutscene state back ON** (VR hands hidden, flat-game arms shown, input off). It turns off again only when the input
  mode really changes. `[inferred-static; whether the game keeps input mode 1 past the flag is NOT measured:
  hypothesis]`

## 2. The likeliest reasons

- **"A few flat seconds after the end, the gun held as in the flat game"** `[hypothesis, two parts]`:
  1. Our flat screen outlives the flag by the settle wait (0.4 s measured, up to 2 s by design). While it is on,
     realcam shows the game's own third-person camera going back to James, who is already playable and holds the gun
     the flat way: literally the flat game on a screen.
  2. If the flag itself drops later than the picture's end (the game handing control back while still "in a
     cutscene"), that time is flat too. Not measurable from the kept logs; their cutscenes were 5 to 6 s long.
  3. After VR is back, the pack's re-entry (1B ⚠️) can keep the flat-game arms and no VR hands for as long as the
     input mode lags.
- **The messy switch, at the end AND at the start** `[verified-live 2026-12-18, the injector's own lines, n=1 each]`:
  turning `VR_2DScreenMode` off makes the injector reallocate the view target 1920 x 1080 -> 3072 x 3264
  ("Reallocating view target", 19:35:39.480) and destroy and recreate every OpenXR swapchain (19:35:39.528 on).
  At the start the same happens the other way, with DLSS recreated too (`NGX CreateFeature`, 19:35:33.515-.555).
  Several frames are rebuilt either way. On top of that, at the end:
  - the view jumps from the game's camera (139-158 cm from James, "not at rest") to his head;
  - the pack moves the menu layer about 0.2 s before ours does ("follows the head false -> true, size 3.5 -> 2,
    distance 5.5 -> 2 (our cutscene screen was not at work)", 19:35:39.250), so the flat picture shrinks and
    head-locks for a few frames before it goes;
  - the pack swaps hands, arm bones and head on its own tick.

  At the start the pack also turned "follows the head" on 0.1 s before our switch (19:35:33.337), and ours turned it
  back off.

## 3. The smallest change to switch back on the cutscene's own end

**Option A (C++, one block): end the wait on the game's camera hand-back, not on a position guess.**
`firstperson.cpp` already reads the camera manager's view target every 0.05 s and ticks before cutscreen
(plugin.cpp:120). `firstperson::real_cutscene_camera()` is true while a non-James, non-camera-animation actor holds
the view. In cutscreen.cpp:178-180, replace

```cpp
if (!camera_at_rest(looked)) return;
```

with a wait that ends when `!firstperson::real_cutscene_camera()` (the view is James's again), keeping a short cap
(`CUTSCENE_SETTLE_MAX_S` down to about 0.5 s) for safety. The `camera_at_rest` line stays only as a log of the
distance.

- Why this should be the right moment `[reported, UE source memory]`: with a blended `SetViewTargetWithBlend`, the
  manager's `ViewTarget` stays the old (cutscene) camera until the blend ends, then becomes the new one. So
  "GetViewTarget is James" is the end of the game's own return move.
- `[hypothesis]` that SH2's return is a view-target blend at all. If it is a cut followed by the spring arm catching
  up, this ends the flat screen at the cut, as `CUTSCENE_SETTLE_MAX_S = 0` would.

**Option A' (no code): `CUTSCENE_SETTLE_MAX_S = 0`** (settings.h:489). The flat screen goes off at the first look
after the flag, as before b075. This is the cheapest A/B, but it brings back b075's "the game took over my camera
again" if the camera's return happens after the flag.

**Option B (Lua, one line), for the pack's re-entry:** at main.lua:3708, instead of
`status.currentGameplayInputMode = 0`, store the pawn's current `GetGameplayInputMode()`. The input-mode block then
reacts only to a real change of the mode, and a cutscene's end cannot switch the pack's cutscene state straight back
on.

Neither change removes the injector's rebuild at the 2D switch. That only goes away by not using `VR_2DScreenMode`
for cutscenes (for example, drawing the cutscene picture on our own room screen in 3D mode): a larger job. A short
fade to black around the switch would hide the rebuilt frames: middle size.

## 4. To measure first (one live cutscene, cheap)

Log lines are needed because the pack's `print()` never reaches the log; the way in is
`dispatch_custom_event("sh2vr_say", ...)`, note 18b. Timestamped, at 0.05 s:

- the game flag;
- the view target's name (firstperson already reads it);
- `GetGameplayInputMode()`;
- when the controller first moves James.

These settle (1) whether the flag drops with the picture's end or later, (2) whether the input mode outlives the
flag, and (3) which actor holds the view during our settle wait.

## 5. Not settled

- Tefa's "a few seconds": no 2026-12-19 log with a cutscene. The 2026-12-18 waits were 0.4-0.5 s, so either that run
  waited the full 2 s, or the flag or the pack's re-entry made up the rest.
- The value `GetGameplayInputMode()` takes in and after a cutscene.
- Whether SH2's return to James is a view-target blend.
