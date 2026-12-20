# 2026-12-20c (/pd, Opus, nothing launched): the pad slot held "connected", a watch for the pad box, no camera shake: b126

Rows `[ID SH2-062]` (fault F-350, the "Your controller has been disconnected" box) and `[ID SH2-067]` (fault F-479, the
pack's main.lua stops loading). Built and installed with the game closed as **b126** = b125 + two new files
(`padhold.cpp`, `camshake.cpp`); saved as `cutscenes/v0.1.0-b126`. Only the plugin changed (every script "same").
**Not run.** Every claim below is `[compile-verified 2026-12-20]` for the code and `[hypothesis]` for the effect.

## 1. The pad box [SH2-062]: the reader's cure, built (`padhold.cpp`)

Source: `inbox/2026-12-17-reader-pad-box.md` (kept: the row links it). In short: with no real pad, the game's only pad is
UEVR's pretence, which (mainline source) lapses 5 minutes after the last VR button press or the moment the hands drop
out of tracking; XInput then answers "not connected", the game sees the slot flip, raises the box and pauses.

**The hold.** First thing in our XInput callback: UEVR's lowest slot (`get_lowest_xinput_index`, 0 if the fork leaves
the table entry empty), the headset up, the answer NOT success -> an empty pad (no buttons, sticks centred, the packet
number kept) and the answer success. A real pad or UEVR's own pretence passes untouched. Our button layer and the hand
modules see the empty pad after it.

**Which step runs last.** UEVR's VR part (decides the pretence) -> us -> uevr_mcp -> uevr_utils -> the Lua pack (dossier
3b). A later step could put "not connected" back and we cannot see it. So the hold counts (lapses and polls held) and the
box watch counts boxes, both in the log: held > 0 and boxes still coming = a later step undoes us (then the hold moves
into the pack's Lua callback, which runs last) or the game has a second route. It cannot help before UEVR's first spoof.

**The box watch (the safety net).** Headset up: every 0.5 s (0.25 s while up) the native
`/Script/GameBase.LostPadWidget` (its blueprint is a child, so the parent's list holds it; native, so no failed 85 ms
lookups) asked `IsVisible`. On a box: `padbox: ... is UP (box N this run; pad held X polls in Y lapse(s))`, then pad A
pressed through our callback for 8 polls (the box takes pad A, KNOWN.md), up to 3 tries 1.5 s apart. When it goes:
`padbox: the box is gone after S s (K A presses of ours)`, then within 4 s only: the pause menu's `ReturnToGame`, then
the engine's `SetGamePaused(false)` if still paused (padbox.py's order, which worked from outside, n=3). The box is never
hidden and the pause never blocked; flat play is untouched.

Switch files in the profile: `sh2vr_padhold_off.txt` (no hold, to compare), `sh2vr_padbox_off.txt` (the box only logged).

**What a run must show** (pretend headset, unattended, 30+ minutes, connector stick commands included, the case that
raised it 17 times in 10 minutes):
- `padhold: the slot said 'not connected': held as connected` lines and NO `padbox: ... is UP` = the cure works.
- Hold lines AND box lines = a later step or a second route; the box watch's lines then say whether pad A cleared it.
- No hold lines at all and boxes = the lapse is not where the reader read it (or the fork's lowest-slot entry is empty:
  look at which slot the box came on).

## 2. main.lua's stop [SH2-067]: not "fixed", on purpose; the shake part built our own way (`camshake.cpp`)

Making main.lua run past line ~3761 (`reticule.registerCustomTargetCallback`, missing from `libs/reticule.lua`) switches on
eleven things at once (note 2026-12-18c section 2): a second gun aim and a second head hand-over every tick (both clash with
our C++), the vault counted as a cutscene, the pack's whole config menu (its saved `enable_raytracing` is TRUE: ray
tracing would come ON, against Tefa's rule), an F2 debug key ... That is Tefa's decision, one row at a time, so the stop
is left as it is.

The one part that needs no decision is row 10, Praydog's camera-shake hooks: the standing rule wants every screen shake
off in VR. Note: those hooks have therefore NEVER run here (the dossier's section 3 of 2026-11-12 says they were installed at
load; that was inferred before the stop was found and is wrong). Built our own way, no hooks and no Blueprint function
forced native (a forced-native BP function called on a half-built object fits an old crash, dossier 3 `[hypothesis]`): the
camera manager's shake modifier (`/Script/Engine.CameraModifier_CameraShake`, which plays every shake, legacy and pattern)
is disabled with its own `DisableModifier(true)` once a second while the headset is up, enabled again when it goes off.
`[reported]` Unreal 5's camera manager skips a disabled modifier when it builds the view (not read in this exe). Which step
runs last: the view is built in the camera manager's update; UEVR adds the eyes' offsets after, so a shake left out never
reaches an eye. Proof line per modifier: `camshake: <name> disabled: before ON, after off`. `sh2vr_camshake_keep.txt` = leave
shakes on (to compare). What a run must show: the line, and a hit or a heavy door with no jolt of the view.

## 3. Left for Tefa

Which of main.lua's other rows (note 2026-12-18c section 2) he wants, one at a time: the door push by hand (row 4, may be
what the double doors want) is the likeliest next; rows 1-3 clash with our C++ and should stay off; row 9 (the config
menu) only after `enable_raytracing` is set false and each setting checked.
