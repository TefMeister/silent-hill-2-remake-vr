# The "Your controller has been disconnected" box: what raises it, and the smallest cure (2026-12-17, the /lm reader)

Row `[ID SH2-062]`, fault F-350. Read only: our notes, the dossier, the game's KNOWN.md, our plugin's source, the
UEVR headers in `dev-archive/native/include/uevr/`, two kept UEVR logs and tonight's log (text only), and the PUBLIC
mainline UEVR source read on GitHub (praydog/UEVR master: `src/mods/VR.cpp`, `VR.hpp`, `src/hooks/XInputHook.cpp`,
`src/Mods.cpp`). Nothing launched, built or disassembled.

Tags: **[read]** = stands in the file named. **[read, mainline]** = read in praydog's public source; PureDark's fork
(the build we run) has no source on disk, so the fork may differ. **[reported]** = my memory of Unreal 5.1's source,
not checked. **[hypothesis]** = a guess that fits.

## 1. In one line

With no real pad plugged in, the game's only "controller" is a pretence UEVR keeps up, and UEVR keeps it up only
while a VR controller button was used in the last 5 minutes (and the hands are tracked). When that lapses the game
is told "no pad in slot 0", and the game answers with the box and a pause. The cure is one line in our own pad
callback that keeps saying "connected". `[read, mainline]` for the mechanism, `[hypothesis]` that it is the whole cause.

## 2. What raises it

**The game's side.** The box is `LostPadWidget_BP_C` (native `/Script/GameBase.LostPadWidget`, an `AskDialogWidget`;
accept keys Enter / pad A / right mouse; `IsVisible`, `IsInfoTypeDisconnected`) `[read: notes 2026-12-10g §6,
2026-12-11 §2, KNOWN.md]`. Unreal's Windows pad code asks XInput for each slot and, when a slot's answer flips from
"connected" to "not connected", tells the game the device is gone; a slot it believes empty is only asked again after
Windows says "devices changed" `[reported]`. So the game's trigger is simply: XInput's answer for the pad's slot
went from success to "not connected".

**UEVR's side** `[read, mainline VR.cpp, on_xinput_get_state and update_action_states]`:
- UEVR hooks XInput's "get state". It calls the real one first, then lets its parts change the answer, in this fixed
  order: UEVR's own VR part, then the C++ plugins, then the Lua scripts (`Mods.cpp`: VR, PluginLoader, LuaLoader).
  The dossier adds the plugins' own order: sh2r, sh2vr, uevr_mcp, uevr_utils `[read: dossier section 3b]`.
- For the lowest slot the game asks about, UEVR's VR part overwrites the answer with "connected" **only if** the
  controllers are allowed, the headset is active, the controller list is not empty, **and a VR button or stick was
  last used within 5 minutes** (`is_using_controllers_within(std::chrono::minutes(5))`). "Used" means an action is
  down (`is_any_action_down()`); a hand that only moves does not count.
- Otherwise the real answer stands: with no real pad, "not connected". That is the flip the game reacts to.
- To get the pad back, UEVR sends the game a fake "devices changed" message and brings the window to the front
  (`post_message(WM_DEVICECHANGE)`, `activate_window()`), but only when a VR button is pressed and the game has not
  asked for 2 s. It logs `Attempting to spoof gamepad connection` / `Successfully spoofed gamepad connection @ 0`.
- Our own notes saw this from the outside: "the game polls the pad ... only after UEVR has spoofed a gamepad
  connection, which the first VR CONTROLLER input causes" `[read: note 2026-10-29b]`.

**It fits what was seen** `[read]`, each one `[hypothesis]` as the cause:
- "Comes up by itself now and then during unattended runs" (4 times in 2 hours, KNOWN.md): nobody presses a VR button
  on the pretend headset, so the 5 minutes run out.
- "When its hands are moved far or parked low" and "after head turns" (note 2026-11-22c, 2026-12-03): the pretend
  hands or head drop out of tracking for a moment, the controller list or the headset-active test fails, and the
  answer flips at once, 5 minutes or not.
- "About once per stick command" through the connector (17 times in 10 minutes, KNOWN.md 2026-12-11): the
  connector's pretend pad is applied AFTER our plugin (dossier section 3b). If it also answers "connected" while its
  3-second command runs and stops when the command ends, every command ends with a disconnect. The connector's
  source is not on disk (only its file in the staging repo), so this is the least checked of the three.
- The kept log `uevr-log_2026-12-03_1616_fullauto-enemy-in-fog.txt` has the pair of spoof lines twice, at 16:17:05
  and again at 16:33:16: the pad was lost and faked again in the middle of that run, the run whose note says the box
  came up `[read]`. The drop itself is never logged; only the recovery is.

**Tonight's real pad** `[read: tonight's UEVR log]`: one `Received WM_DEVICECHANGE` at 01:45:24 followed by
`Successfully spoofed gamepad connection @ 0`, with no "Attempting" line before it: a real device change from
Windows (the pad being plugged in), not UEVR's fake one. That is the one pause. `[hypothesis]` With a real pad left
connected in slot 0 the real answer is always "connected", nothing flips, and the box should stop coming, until the
pad itself goes to sleep or is unplugged. Not tested.

## 3. The smallest cure: keep the slot "connected" in our own callback

Our plugin already has the callback and ignores the answer it could change:
`void on_xinput_get_state(uint32_t*, uint32_t, XINPUT_STATE* state)` in `dev-archive/native/src/plugin.cpp` (the
first two arguments are unnamed) `[read]`. The header says what they are: `retval, dwUserIndex, pState`
(`include/uevr/API.h` line 165), and the VR table has `get_lowest_xinput_index()` (line 598) `[read]`.

The change, in words:
1. Name the first two arguments.
2. If the slot is UEVR's lowest slot and the headset is up and the answer is NOT success: clear the state to an
   empty pad (no buttons, sticks centred) and set the answer to success. Log it once per change, not per call.
3. Do nothing when the answer is already success (a real pad, or UEVR's own pretence).
4. Behind a switch file first, like the other new pieces (`sh2vr_padhold.txt`), default ON once it has held a run.

Why this is enough `[hypothesis]`: the game never sees the flip, so it never raises the box and never stops asking;
UEVR's re-spoof dance (the fake Windows message, the window pulled to the front) is then never needed either.

**Which step runs last.** After our callback come `uevr_mcp`, `uevr_utils` and the Lua pack, in that order, and
the value left after the last of them is what the game gets `[read, mainline XInputHook.cpp: one `ret` passed to
every part, then returned]`. None of them is known to set the answer back to "not connected", but the connector is
unread. So build it to prove its own effect: count the calls where we turned a "not connected" into "connected",
and separately watch the box (section 4). The box still coming while our counter rises = a later step undoes us
(then the hold moves into the Lua pack's callback, which runs last), or the game has a second route.

Limits, said plainly:
- It cannot help before UEVR's FIRST spoof: until the game asks about the slot at all, our callback does not run.
  That first step stays UEVR's.
- It does not stop a pause caused by a REAL pad arriving or leaving (tonight's case): that is a true device change
  from Windows, and the game may also pause on its own "input device changed" logic. Not read.
- The fork's code may differ from mainline in the 5-minute rule. The cure does not depend on the number.

## 4. The safety net: dismiss it by itself (after the fact, so second choice)

A watch in the plugin's tick, VR only: when a live `LostPadWidget` says `IsVisible`, (1) accept it, (2) call
`ReturnToGame()` on the live `InGameMenuWidget_BP_C` if there is one, (3) `SetGamePaused(false)` only if still
paused. This is the order our tools already use and it works from outside `[read: `padbox.py`, KNOWN.md,
verified-live there n=3]`. Open: the box's own accept function is not written down anywhere (`padbox.py look`
prints the widget's functions; its output was not kept); until it is, step (1) is a key press, and "Enter at the box
hides it and leaves the pause menu" `[read]`, so steps 2 and 3 are needed.

Step that runs last here: the game's own pause logic runs before our watch sees the box, so the game is paused for at
least a frame or a poll interval however fast we are. It annotates and repairs; it does not prevent. Worth having for
two reasons only: it writes the log line State-o-matiC wants ("pad box up", KNOWN.md's tool idea), and it catches the
real-pad cases that section 3 cannot.

Do not hide the widget or block the game's pause call instead: a real player with a real pad whose batteries die
should still get the box.

## 5. Cheap checks before building, none needs a build

1. The next pretend-headset run: note each box time, then look in UEVR's log for the next `Attempting to spoof`
   line. A box at about 5 minutes after the last VR button press = the timer; a box right after a hand move = the
   tracking test. (Text only.)
2. One run with the real pad left plugged in from the start: no box in 30 minutes = section 2's reading holds, and
   on this PC the pad alone is a workaround for timing runs.
3. One stick command through the connector with the real pad plugged in: if the box still comes, the connector is
   doing something of its own.

## 6. Not established

- What the fork's VR part does where mainline has the 5-minute rule (no fork source on disk).
- Whether the connector sets the answer itself (its source is not on disk).
- The game's own code between "slot disconnected" and the box (GameBase was not read; `[reported]` only).
- Whether the box has ever come up for Tefa in the real headset in play. Every sighting in the notes is on the
  pretend headset, except tonight's pause when the pad was plugged in.
