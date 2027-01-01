# 2027-01-01: our own roomscale walk, the vault jerk, melee silence, our own stops; b241 to b248

An unattended `/lm` window (Tefa: "headset needs rest ... pc is all yours"), pretend headset and desk, 03:46 to about 04:50.
Save used: `mannequin-killed-gun-and-drink-taken` (through `saveswap.py`; Tefa's 14 saves put back by hash after every run).
Nothing here has been worn or heard by a person. **b248 is installed.**

## 1. The lean: our own walk in place of the injector's (SH2-224, SH2-003); b241

**Why the view stopped at the desk** `[inferred-static 2026-12-31, the injector's source]`: the injector moves James by the
head's distance from the room's centre point and then puts the centre under the head whether or not he could move.

**What was built** (`headwalk.cpp`, `leanrule.h`, 26 number tests):
- `VR_RoomscaleMovement` stays off for good (`roomscale.cpp` still decides WHEN James may be walked by the head).
- The head's offset in the world is not worked out, it is MEASURED from the injector's own picture: the middle of the two
  eyes it hands back, less the game's eye it was handed (`on_pre/post_calculate_stereo_view_offset`), on the level. The
  same offset in the room's metres is read at the same moment and must agree (`leanrule::agree`).
- James is moved along that offset with a swept move (`K2_SetActorLocation`, sweep on) and the room's centre point takes
  the SAME SHARE of the room offset. No turn, scale or formula of the injector's is needed, and the picture does not
  change by the move. What he could not go stays as the head's free offset.
- The first 25 cm are a lean (Tefa's number): James stands. Past them he follows (at 120 cm/s or one and a half times
  the head's speed) until the head rests over him (under 5 cm, slower than 8 cm/s, for half a second).
- `sh2vr_injectorwalk.txt` in the profile = the injector's own walk again (to compare).

**Measured on the pretend headset, b241** `[measured, n=1 each]` (the head moved by `head_pose_command.json`, James read
through the connector):
- head 20 cm aside: the centre point stays, James stays;
- head 60 cm aside: James moved 60.4 cm, the centre point is under the head; back: James at the same spot to the millimetre;
- stepping on in 60 cm steps: a kerb stops him for one move (17 of 60 cm), he is over it in the next frames;
- at a wall: James stops, the centre point stays, the head went on to 4.7 m past him (the log: "James is stopped by
  something ... the view is not held back");
- at that wall: head 40 cm into it and held: offset 40 cm, James does not move; head back: offset 0, James where he was.

**Not known:** how it feels; whether the body's catching up after a lean is seen; slopes and stairs (a swept level move
stops at a rise until the game's own walking lifts him: the kerb). **New, from this:** the head can now pass through a
wall or a locked door while James stays behind it (SH2-235: fade the picture there).

The body turning in small steps (SH2-223) did not fall out of this: its own row.

## 2. The vault jerk is the view's place switching, not roomscale (SH2-231, F-803); b242, b243

**The recorder** (`viewtrace.cpp`, a probe; `sh2vr_viewtrace.txt` in the profile = one log line a frame: the view, its step,
the game's eye, James, the room offset) and `tools/sim/vaulttrace.py` (one vault over the house window of EastCity_13 on
the pretend headset: James put outside, walked to the sill by moving the pretend head, interact posted to the window,
the head gliding 10 cm during the vault).

**What the frames show** `[measured 2027-01-01, b242, n=2 vaults, the same with the injector's walk and with ours]`:
- in play the game's eye is James's own middle, 79.6 cm over his place; in a vault it is the place between his eyes
  (19 to 25 cm further forward, 8 to 9 cm lower): the pack counts a move as a cutscene and switches the view;
- at the start, three frames in a row: 14 cm BACK and 7.6 down (one frame, at the moment "the game's camera animation
  took the view ... handed back"), then 30 cm forward, then 9 more = Tefa's "pulls back and forth";
- at the end, one frame: 19 cm back and 8.5 up (the pack switches back; our old glide of the camera part no longer
  decides the view there);
- in between, one frame drops 6 cm when he lands.
So roomscale going off and on is not the cause (the prompt's first suspect) `[disproved for this jerk]`.

**The cure** (`viewease.cpp`, `easerule.h`, 12 number tests on the recorded frames): the last step before the injector
builds the view. Near a move (from its start to 1.5 s after its end, never a death) a frame of the game's eye that is
more than 4 cm out of line starts a 0.4 s glide: the eye handed on goes towards the eye wanted, softly at first, and is
exactly on it when the glide is over, though the eye keeps moving. `sh2vr_noviewease.txt` = off.

**Measured, b243, the same build** `[measured]`: the largest out-of-line step of one frame: smoothing off 43.8 cm;
on 3.1, 2.4, 2.6 cm (n=3 vaults; the 25 cm head glide in the last one is in that number).

**Not known:** whether the start now feels like a slide (25 cm in 0.4 s); squeezes, crawls and climbs were not recorded.

The connector's key press did not start the vault 2 times of 3; `quietkey.py e` (now with letters) did, 5 of 5.

## 3. Melee silent until it hits (SH2-232); the old whoosh mute had never worked (SH2-040); b244 crashed, b245

**Why nothing was ever refused** `[measured 2027-01-01, the connector]`: `meleesound.cpp` asked the notify for a field
`AudioEvent`. That is a PARAMETER of `ProcessNotify`; the blueprint notify's own field is `Event`. Every name read
"(no AudioEvent)" (16 of 16 lines in all kept logs) and the report always said "0 refused".

**What James's melee animations play by notify** `[measured, every AnimNotify_SHAkEvent under
.../JamesSunderland/Animation/Combat/Melee and NoWeapon]`: in the attack animations (`.../Combat/Melee/Attacks/...`) only
the weapon's whoosh (`Play_Wpn_Meele_Whooshes_Hard/Medium/Soft`), his voice (`Play_VO_Ja_NV_Grunt_SwingMiss_Short`,
`..._Grunt_Hit_Heavy_Short/Long`, `..._Charge_Heavy_Long`) and the cloth of jacket and jeans. No impact sound: the hits
come from the game's hit code. Hurt, puke, dodge and struggle sounds sit in other animations.

**The rule** (`meleesound_rule.h`, 13 tests): every notify sound of a James attack animation is refused; elsewhere a
James whoosh while he attacks (the old rule, now with names that read).

**b244 crashed the game** `[measured, 04:22:10, crash folder UECC-...4A2F91]`: refusing by answering "do not run the
function" killed it at the first refused sound (an access violation in the script machine: `ProcessNotify` is called
from the notify's blueprint, and the function itself reads its arguments out of the script). **b245:** the function
always runs; the notify's `Event` field is emptied before it and put back after it (post-hook). Attack animation played
3 times through the connector (`PlayAnimMontage`, `James_Atck_V1_Hit1`): 24 refused, 24 put back, the game up.

**Not known:** whether it is silent to the ear (an emptied event should post nothing; nobody listened), whether the real
impacts still sound, and whether Tefa misses the cloth.

## 4. Our own stops: named and taken out (SH2-227, F-802); b246 to b248

`selfprof::Sub` names the two longest single jobs inside a group in the cost line (b246). On the street, standing
`[measured, pretend headset]`:
- `tuning` 6 to 7 ms in one go every 5 s: every row looked up by name each check. Now a found setting is kept.
- `wirepaint` 5 to 6 ms every 3 s (12 to 14 ms seen): the scan of every mesh and mesh part of the loaded world; b247
  spread it over frames and showed that FETCHING the two lists is itself 4 to 5 ms. Now a scan is made only for 12 s
  after the count of loaded world parts changed, else once a minute, and still in slices of 0.25 ms.
- `placelog` 3 to 4 ms once a second (six look-ups by name; it is on as Tefa plays): kept through `ue::cvar`.
Result: the longest single go of ours 6.2 to 7.3 ms on b246, **1.6 to 2.2 ms on b248**; the group 0.17 -> 0.10 ms a frame.
Left: `steadylight` 1.0 to 1.5 ms a second; the 131 ms when the mannequin room's part of the world loads (`places`) and
the 53 ms after a load were not looked at.

## 5. The eye glitch: the refresh lead does not hold on the pretend headset (SH2-082)

`tools/sim/eyepop.py`: two-eye pictures before and after a whole refresh of the far-light store (what `lightfresh` does
when a part of the world loads), against a control with nothing done; per picture the difference between the eyes in
12 x 8 tiles, less the base. Street at the save, beside the house (-9813 31319), a dark room near the mannequin room's
door (-9865 30240): **the refresh changes the eyes no more than the control** (worst tile 2.7 / 3.3 / 1.0 of 255 with,
1.7 / 3.0 / 1.0 without) `[measured, n=1 each place, pretend headset]`. Limits: the first picture comes 0.4 s after the
refresh; tiles hide single dots; the room's picture is nearly black. So `[hypothesis]` weakened, not disproved; the
no-build test in the headset (`sh2vr_lightfresh.txt` = 1) is still the cheapest answer.

## 6. Tools and facts for the next run

- The pretend head walks James now (b241): 60 cm steps of the head at 1 s each take him down a street; facing is the
  pretend head's yaw (radians, + = left; -1.693 looks along the game's +Y from the start direction at that save).
- The house window of EastCity_13: vault 0 at -9879 31225; James at -9806 31080 is on the street side, 31319 the far side.
- `montage.py`-style test (the connector's `PlayAnimMontage` on the pawn) plays any of James's montages: sounds, notifies
  and hooks can be tested without a swing.
