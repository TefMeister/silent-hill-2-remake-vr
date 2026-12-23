# The fix build (SH2-108, SH2-109, SH2-110): the robot's steps

Written 2026-12-23 with no game running: **none of these files has been played yet.** For the first build after b177, on the
pretend headset with VR Bench, AFTER part 6's own files (`../2026-12-23c-left-hand-and-bolt/README.md`): this build
carries both. Played by `dev-archive/tools/sim/robot.py`; `ng.sh` and `cycle.sh` are in `../2026-12-23-new-weapons-part-4/`.
All three guns are owned on Tefa's profile. Ammo is spent: note `sh2vr_newgun_state.txt` before, put it back after.

| File | Good | Bad, and what it means |
| --- | --- | --- |
| `trigger-held.txt` | `a shot (4 -> 3)`, `LEVER WORKED (the right hand's flick)`, `the trigger was still held when the wait ... ended`, then nothing until the fresh pull: `a shot (3 -> 2)` | a shot, a melee weapon or `the game took the slot back` between the lever and the let-go: the held pull still gets through. No `TWO HANDS` at the start: the left hand's place, see part 6's `sawnoff-front.txt` |
| `tommy-held.txt` | dry, `MAGAZINE IN`, `the bolt is OWED`, `BOLT WORKED`, the `still held` line, NO shot until the fresh pull, then a burst | shots at `bolt-let-go` or `still-held`: the hold counts as ours again |
| `swap-ours.txt` | three `steps aside with N round(s) for ...` lines, each followed by `DRAWN` and `shown`; one shot with each gun; every gun comes back with the rounds it left with; at the end `AWAY` and an empty hand | `the game took the slot back by itself` after a `steps aside`: the game's change of weapon runs into ours. The first gun still in the picture: it was not hidden. An invisible hand: the game's gun was left hidden |
| (the same run) | `smooth: gun in hand, strength 4.0` stays on through every change, and one `smooth: gun ... raw N deg, drawn M deg` line with M under N | `smooth: raw in hand` while a gun of ours is out |

One picture after each change of gun in `swap-ours.txt` (`say=...-expected`).

If something shows that could be part 6's or a fix's: part 6 alone is the source at commit `f055294`.
