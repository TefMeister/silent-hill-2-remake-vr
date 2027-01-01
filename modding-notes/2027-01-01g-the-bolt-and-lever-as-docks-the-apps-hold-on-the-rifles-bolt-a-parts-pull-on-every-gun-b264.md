# Silent Hill 2: the rest of step B: the tommy gun's bolt and the sawn-off's lever as docks, the app's hold on the rifle's bolt, a part's pull on every gun (b264, SH2-105 steps 3 to 5)

2027-01-01, afternoon. The EVP developer window, the PC to itself, the OpenXR Simulator with VR Bench's robot hands. Nobody wore anything.
One build (b264) holds all of it: the three steps were written together and run one after the other in the same sittings.

## 1. The guns of ours loaded with nobody there (a testing aid, no build)

The revolver and the tommy gun were empty in the armory save ("click ... is empty"), so b263's shot test never fired them.
`newgun.cpp` already takes `<gun> rounds N` from its dev command file in the profile: `dev-archive/tools/sim/gunload.py <revolver|sawnoff|tommy> [n]`
writes that line and waits for the log to answer. Never in a shipped default: the file is only written by a test.
`live_shot.py` (Enhanced VR Presence) on b263: the Revolver 11 of 11, the Tommy Gun 11 of 11 (a 0.2 s pull fires two rounds: it is
automatic; the held frame, the kick on the hand and the muzzle's rise all read the same as the handgun's) `[verified-live 2027-01-01, simulator, n=1 each]`.

## 2. The tommy gun's bolt and the sawn-off's lever told to the half as the game's OWN docks (b264)

- `tommy.h/.cpp`: `bolt_in_hand()`, `bolt_travel()` (0..1); `sawnoff.h/.cpp`: `lever_in_hand()`, `lever_pos()` (0..1).
- `evpgun.cpp` `gun_docked`: the left hand on the knob = the row `bolt`, on the lever = the row `lever` (`settings_evp.h` `EVP_ROW_LEVER`),
  beside the slide, the magazine, the front and the rifle's bolt. The half then places NOTHING (the game's own hand code has the hand)
  and gives the hand the row's spot word, so the pose file `<gun> @ bolt` / `@ lever` is taken while the part is worked.
- `gun_part`'s `pulled` is the real hand's pull there (the knob's travel, the lever's swing), so the half reads a move's keys and key
  poses by how far the part is worked, as it does under the app's slider.
- A testing aid: the bridge value `evp.test_owe_bolt` (write 1): the tommy gun's knob only takes a hand while the bolt is OWED (after a
  dry magazine); the value makes it owed once (`tommy::owe_bolt`).
- Proof: `dev-archive/tools/sim/evp_dock.py <row>`: the robot's left hand takes the part with LG, pulls 9 cm back along the barrel,
  lets go. `lever` 5 of 5, `bolt` 5 of 5 (twice each, the second time on the final build): the spot is the row's own, `held_off_cm` is -1
  and `dock` 1 (the game's hand code has the hand), the state's part is pulled "by the hand" up to 1.00, the spot holds the whole pull
  `[verified-live 2027-01-01, simulator, n=2]`.

## 3. The app's hold of the RIGHT hand on the rifle's bolt (b264)

The gun hangs on the right hand, so a hold of that hand on its own gun chased itself (b256). The way, as planned: lock the rifle in the
left hand first.
- `rhbolt.cpp`: a new phase `APP`. `rhbolt::app_lock(want)` is said every tick by `evphand.cpp` while the app holds the right hand on the
  rifle's row `bolt`. The lock is rhbolt's own (the rifle trails the LEFT controller, both hands drawn on it), taken from where the rifle
  IS, by nobody's buttons. `app_locked()` = the lock has its place; only then is the right hand placed (`ik::override_evp`, the last word
  on the hand; rhbolt's own grip hold stands under it).
- The rifle is drawn one step behind its trail (so hands do not slide on it): `rhbolt::drawn_this_frame` gives that pose and
  `evphand.cpp` carries the hold from the gun as read this tick onto the gun as drawn this frame.
- **A fault of the first try, found by the run:** when the app let go, the rifle stayed floating where it had trailed. Nobody was
  two-handed, so `twohand.cpp` had never read the rifle's place in the right hand and `put_in_place` said no. Now rhbolt reads the
  mesh's relative place at the app's lock (`g_app_rel`) and puts it back itself at the hand-over; it also gives back the left hand's
  override (`to_off`), which only `twohand.cpp` did until now.
- `right_not_placed` is false for that row (and stays false while the lock is being taken: one or two frames).
- New in the state: `held_reach` `[left, right]`: a held hand's hold from its shoulder in ARM LENGTHS (`ik::reach_cm`; over 1 = no arm
  gets there). Found by the run: the pretend body stands far behind the pretend head, so at rest the bolt is 1.18 arm lengths from the
  right shoulder and the hand ends 10.5 cm short. That is the arm's reach, not the hold: with the rifle brought 20 cm in, 0.97 arm
  lengths, 0.0 cm from the hold.
- Proof: `dev-archive/tools/sim/evp_bolt.py`: 8 of 8, twice: placed (spot `bolt`); the lock takes the rifle where it is (0.0 cm);
  the left controller 20 cm in, the rifle comes with it (20.0 cm); in reach the hand ends ON the hold (0.0 cm); the Moves slider at the
  end: the row rides 8.0 cm back and the hand stays on it; let go: the right hand is its controller's, the rifle back in the right hand
  0.3 cm from where it was `[verified-live 2027-01-01, simulator, n=2]`. `live_test.py` on the rifle: 22 of 22 (the bolt's reach said, not judged).
- `[which step runs last]` the app's hold is the last word on the right hand's target (controller, two-hand turn, rhbolt's lock, the
  app's hold, then smoothing is skipped, then the kick); rhbolt writes the gun at every view, after UEVR and twohand.

## 4. A part's pull, every gun (b264)

`settings_evp.h` `EVP_PULLS`: one line per gun and part, with the KIND of showing:

| Gun | Part | Kind | What is seen |
|---|---|---|---|
| Handgun | slide | TWO_PLACES, 12 cm | the game draws it home or locked back (past half); the row rides the pull |
| Handgun | magazine | RIDE_DOWN, 12 cm | nothing of the gun moves (the game draws the magazine in or gone); the row rides down |
| Shotgun | pump | RIDE, 8 cm | nothing of the gun moves (the pump only moves inside the game's own animation); the row rides back |
| Hunting Rifle | bolt | RIDE, 8 cm | the same; the right hand rides it under the lock |
| Revolver | cylinder | SWING | the cylinder really swings out, held part-way (`newgun::swing_part`) |
| Sawn-off | lever | TURN, `lever_deg` (60) | the lever really turns; it turns about its own middle, so the row stays |
| Tommy Gun | bolt | SLIDE, `bolt_cm` (4) | the knob really slides back |
| Tommy Gun | magazine | DROP, 12 cm | the magazine really drops straight down (`newgun::shift_part`) |

- The game's long guns cannot be SHOWN part-way: their pump and bolt are bones of a skeletal mesh that only the game's own animation
  moves (the pack stops those montages). The hand on them does ride the pull, which is what a key pose needs. Showing the part itself
  would mean driving the gun mesh's animation by hand: not tried `[inferred-static]`.
- A real hand's pull reads the same keys: the pump's slide (`twohand::pump_slide_cm`), the rifle's bolt (`rhbolt::pull01`), the knob, the lever.
- Found by the run: the pistol's slide row went 15.6 cm for a 12 cm pull, because past half the game draws the slide locked back and its
  socket had gone 3.6 cm by itself. The row now rides from the socket's place while drawn HOME (12.0 cm).
- The app goes from row to row without letting go: the half says the new part's pull first and the old one's end after it, in one tick.
  An end now only ends its own part (the first version dropped the new pull for a tick).
- Proof: `enhanced-vr-presence/tools/live_pull.py silent-hill-2` on all six guns: every row with a move, the slider at 0 / half / end /
  0: the state's part pulled by the app, the row's place measured in the gun's axes, the held hand on its hold the whole way:
  Handgun 12 of 12 (slide 12.0 cm back, magazine 12.0 down), Shotgun 7 of 7 (8.0 back), Hunting Rifle 6 of 6 (8.0 back), Revolver 7 of 7
  (the cylinder 3.1 cm out: 2.8 left, 1.4 down), Sawn-off 7 of 7 (turned; the row stays), Tommy Gun 11 of 11 (the knob 4.0 back, the
  magazine 12.0 down: both read from the PARTS' own places) `[verified-live 2027-01-01, simulator, n=1 to 2 a gun]`.

## The whole set once more, on the final build

Handgun: `live_pull` 12/12, `live_test` 23/23, `evp_grab slide` 6/6, `live_shot` 11/11. Hunting Rifle: `evp_bolt` 8/8. Sawn-off:
`evp_dock lever` 5/5. Tommy Gun: `evp_dock bolt` 5/5, `live_pull` 11/11.

Two things that looked like faults and were not: (a) `live_shot` said "no shot came" when its `--shoot` line carried a Git Bash path
(`/c/...`): the trigger script never started. Give it a `C:/...` path. (b) a third `live_shot` in a row on the handgun fails its last
lines: ten rounds are spent. (c) a state written on a shot's very first frame says the kick and a hand still at rest (the hand's
offset is from the solve one frame before): `live_shot.py` now waits for a look where the hand has moved.

## Not known

- Nobody has worn any of b254 to b264. How the right hand looks on the bolt, how the parts look part-way, is not known; the save is dark, no picture was taken.
- The shotgun, the rifle and the sawn-off are still not FIRED under the shot test (each needs its pump, bolt or lever between two shots).
- The row `port` on the long guns is still never the half's own in play (twohand.cpp takes every left grip in its cone): as meant.

## Files

`evpgun.cpp` (now 290 lines), `evphand.cpp`, `evplink.cpp`, `evpgame.h`, `settings_evp.h`, `rhbolt.cpp/.h`, `tommy.cpp/.h`, `sawnoff.cpp/.h`,
`twohand.cpp/.h` (one accessor), `newgun.cpp/.h`, `newgun_hold.cpp`, `newgun_impl.h`, `ik.cpp/.h` (+5 lines: `reach_cm`; the file is 877
lines, over its 800 budget: still "fix later", the board's SH2-105 [PD] row). Tools: `tools/sim/gunload.py`, `evp_dock.py`, `evp_bolt.py`.
