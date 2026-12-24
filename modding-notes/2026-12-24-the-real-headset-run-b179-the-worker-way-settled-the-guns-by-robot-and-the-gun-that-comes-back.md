# The real headset, nobody wearing it: the worker way settled, the guns by robot hands, and the gun that comes back

2026-12-24, 16:52 to 17:16, /lm, Quest 3 awake on the desk through Virtual Desktop, VR Bench's hands, b179 (unchanged), DLSS
Balanced. Asked by Tefa: "run checks on all the work done, anything you can check yourself in the real headset please".
Steps, logs, pictures: `dev-archive/recon/2026-12-24-real-headset-checks/`. Nothing here was worn: how it FEELS is Tefa's.
Saves put back (same by hash), the new guns' rounds put back, every switch put back, game closed by its own quit.

## 1. SH2-049: the worker way (the Oblivion Remastered Performance Fix's idea) gives this game nothing

`abtime2.py`, 3 rounds, 10 s a phase, card at 96 %. Milliseconds a frame `[measured, n=3 rounds, real headset]`:

| Setting | Town start (big map) | Puddle street (3565, 49461, 110) |
| --- | --- | --- |
| A the game's own way | 14.65 14.35 14.25 14.60 = 14.46 | 16.35 16.15 16.80 16.80 = 16.52 |
| B worker way | 15.25 15.00 15.25 = 15.17 | 17.20 17.05 17.60 = 17.28 |
| C B + PassMin 16, PassMax 128 | 14.55 14.20 14.50 = 14.42 | not run |
| D C + MinDrawsPerParallelCmdList 256 | 14.30 14.05 14.45 = 14.27 | 16.10 17.45 16.65 = 16.73 |
| E D's switches, worker way off | not run | 16.00 16.65 16.50 = 16.38 |

- The worker way alone loses 0.7 to 0.76 ms, 6 rounds of 6. Bundling the small packages removes the loss, which is what
  LTSharpe's explanation predicts.
- Against the game's own way nothing is gained beyond the drift: -0.19 ms at one place, +0.21 ms at the other.
- **Verdict: stays off.** Nothing of the Oblivion fix is in our mod. The FABLE job "why does it lose" is answered.
- Our own mod's cost there: 0.65 to 0.68 ms a frame (0.73 to 0.79 in the armory while drawing guns).

## 2. The guns, robot hands, on the real headset for the first time

`SH2_ROBOT_HEAD=real` makes `tools/sim/robot.py` read where the real headset is and shift the step files' places to it (the room's
zero is at the headset there, not on the floor); without it the script is as before. All `[verified-live 2026-12-24, real headset, n=1]`:

| What | Run | Result |
| --- | --- | --- |
| every gun drawn and put back | 04, 09 | PASS |
| tommy gun: 9 shots, magazine out, empty click, new one by hand (111 to 81), shoots | 05 | PASS |
| sawn-off: 3 shots, a pull with the lever owed refused, lever by the left hand and by the flick | 06 | PASS |
| tommy gun to sawn-off directly | 06 | PASS |
| stuck reload cured (SH2-113, "14 -> 0"), then every draw comes | 07, 08 | PASS, twice |
| shotgun: a pull with the pump owed refused, put back, the rifle at once | 08 | PASS |
| pistol: magazine by hand; shot empty, click, magazine, pull refused until the slide, slide 12.2 cm, fires | 08, 10 | PASS |
| "switched off by somebody else" (SH2-114) | the whole run | 0 lines: the fault did not come |

Not played: the revolver's reload, the pump, shells into the shotgun, the rifle's bolt and rounds, shots in the inventory
(SH2-116), the crooked rifle (SH2-115), steadying.

## 3. F-560 / SH2-117: it is not only the pistol, and it comes in spells

After a gun is put away the game draws one again through its own draw (combat state 2 EquipWeapon, with the arm animation), 0.2 to
1.0 s later. Today it brought back the SHOTGUN too, the gun just put away, and it also happened with the game's own guns only.

- It comes in spells `[verified-live, n=2 spells]`: 17:06:58 to 17:07:05 (run-01, 3 of the last 3 put-aways) and 17:13:33 to 17:14:37
  (runs 11 and 12, 12 put-aways, every one). Between and after them, runs 02 to 09, 13 and 14: about 20 put-aways, none.
- `[disproved]` the picture tool causes it: runs 01 and 11 took pictures, but run 12 had it 8 times without one.
- `[disproved]` the length of the grip press: 0.08 to 1.0 s, no difference.
- `[inferred-static]` the grips never reach the game (`buttons.cpp`: LB is only the run, RB only the quick turn), so it is not the
  game reading our grip as a button.
- Frame time and the mod's own log lines are the same in good and bad minutes. The combat state goes 0 to 2 by itself.
- Both spells began in a run where the REVOLVER had been put away just before and the shotgun was next `[hypothesis: the revolver, one of
  our own guns that sits on the game's pistol, leaves a request behind]`; but run 04 and 09 have the same order without it.
- With the connector's call recorder on it stopped (run 13), as on 2026-12-23, and stayed away after it (run 14).

Next: read who asks for the draw (the weapon manager's request fields in memory, read with modewatch, not the recorder, which ends it).
The cheap cure stays: after our put-away, watch 1.5 s and put away what the game draws by itself.
