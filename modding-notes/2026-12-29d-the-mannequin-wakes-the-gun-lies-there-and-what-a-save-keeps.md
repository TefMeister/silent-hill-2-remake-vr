# 2026-12-29d: the mannequin wakes by itself, the gun lies on the table, and what a save keeps [SH2-149 steps 4 to 7; SH2-151]

/lm, pretend headset, nobody in it. Goes on from note `2026-12-29c`; the plan is `2026-12-29b`. Scripts:
`dev-archive/recon/2026-12-29d-wakes-gun-saves/`; the reader's work on copies of saves: `dev-archive/recon/2026-12-29d-save-reading/`
and `engine-research/inbox/2026-12-29-reader-what-a-save-keeps-of-a-spawner.md`. Start save: `mannequin-room-door`.

## 1. The wake words, each alone (list with only that word)

| Word | What was done | What came | Tag |
| --- | --- | --- | --- |
| `near:PL-002:150` | James in steps of 30 cm from the door to the desk | woke with the head 143 cm from the gun's place | `[verified-live 2026-12-29, n=2]` |
| `close:100` | steps to the table's far end | woke with the head 98 cm from it over the floor | `[verified-live 2026-12-29, n=1]` |
| `look:2.5` | looked 1.3 s, away 4 s, looked again | still asleep while away; woke 1.4 s into the second look, 2.6 s in all | `[verified-live 2026-12-29, n=1]` |
| `look:2.5` through a wall | 6 s straight at it from outside the room | asleep; the log names the wall as what is in between | `[verified-live 2026-12-29, n=1]` |
| `look:2.5` at the gun from the door | 6 s | asleep: a wall piece hides its chest from there (7.1 degrees off) | `[verified-live 2026-12-29, n=1]` |
| `hurt` | 40 points taken through its health part | woke at once, 160 of 200 left | `[verified-live 2026-12-29, n=1]` |

- Not run yet: two minutes asleep at the door with the whole shipped line; a hand (not the head) as what comes near.
- **Seen from the squeeze gap the gun and the mannequin are only about 3.5 degrees apart** `[measured]`: where its chest is in plain
  view, looking at the gun is also looking at the mannequin (15 degrees). A line can carry its own angle (`look:2.5:5`).

**Woken near the gun it did not attack** `[verified-live, n=3 wakes]`: it had not noticed James and went "Back to SP" (its spawner)
over and over. `SetArchEnemy` and `SetForcedEnemy` did not change that (6 s each, n=1 each). **`ForceChase(James, true)` did: taunt,
scream, attack at 4.1 s** (n=1). Built into the wake; NOT yet seen on the new build.

**The dev hit.** `TakePointDamage` on the figure took nothing (200 -> 200). `MaiHealth.ReceiveDamage(points, James)` takes it.

## 2. The gun on the table

- The game's own pickup `ItemBase_BP_C` (class path `/Game/Game/Gameplay/Interactions/Items/ItemBase_BP`, NOT `/Gameplay/Items/`) made
  by the mod with row `Pistol` lies there with the game's own model `Handgun_01_A`. The model comes a moment after the making, so the
  log's "its model: NONE" at that moment means nothing.
- **At -10050 30670 it is hidden under the papers.** At **-10045 30692 92, facing 20** it is in plain view between the med box and the
  papers (picture `gun1.jpg` in the local work folder).
- Its prompt icon is awake and watches James (`State` 1, `ObservedActor` James); the game's own matchbox reads 2.
- **Taking it is NOT shown yet.** E, the connector's pad A and the simulator's own A button did nothing, and the same presses did not
  take the game's own matchbox or health drinks either. Cause of the first tries `[measured]`: the game had not asked for a pad even
  once (`0 polls`); it does after the first trigger pull ("spoofed gamepad connection" in the log). After that the simulator's A
  still did not reach the mod's button layer. NEXT: a start with VR Bench on, then `tools/sim/press.py a`.
- The item table's rows can be read straight from memory (`row.py`): 338 rows; the model's name sits at +0x20 of a row.

## 3. What a save keeps (SH2-149 step 7)

- A spawner of ours comes back with a save, and **a mannequin killed in its sleep came back dead with it** `[verified-live, n=1]`.
- **It came back STANDING, like a statue** (it was killed asleep and never fell). To check with a real kill, awake.
- Marks that survive a save: `Spawn Death Type`, `MonsterLethargic`, `_ReviveCounter`, `_EnterCounter`, `_OverridenMaxNumber`. Lost:
  `AutoRespawnDelay`, `_UniqueTag`, the `LookAt...` three, the class pointers `[measured, n=1 save and load]`.
- **"Killed" is written in `_OverridenMaxNumber` of the spawner's `MaiReincarnation` part. The field is ONE BYTE.** The first build
  wrote it as a four-byte number and would have spilled into the revive counters; fixed (mark 149) before any kill was tried.
- The spawner's own `Guid` is all zeros in the session that makes it and real after a load. Two placed enemies made in one session
  would share it `[inferred-static]`.
- **Vanilla with a second-round save: NO mannequin** `[verified-live 2026-12-29 13:58, n=1 start]`. The save `sh2-149-second-save-asleep`
  (made after loading `mannequin-room-door`, the mannequin alive and asleep) started in Vanilla: only our empty spawner stands
  there, no figure, also with James beside the spot for 12 s. The reader's fear (it comes back awake) did not come true here.
- **But our PICKUP is kept by the save too, and it comes back in Vanilla without a name** (`RowName` None, at -10050 30670 91)
  `[verified-live, n=1]`. Not looked at: whether it shows a prompt there. To check at the next Vanilla start, then decide whether it
  must be kept out of the save.
- The played time IS in the slot file's header (note 2026-12-29c said it was not found). Fall-back only.

## 4. Things about driving this game

- The game's camera manager is NOT the head: it stood about 1 m behind James and did not turn with the head `[measured]`. The real eye
  comes from the end of UEVR's view step; the look rule uses that.
- Pretend head: game yaw = minus the simulator's raw yaw (raw +90 = James faces -90). James turns with it `[measured]`.
- A removed spawner stays in the object list for about a minute, without a figure.
- The radio: `SHRadio.SetEnemyIgnored(InEnemyPawn, bInShouldBeIgnored)`. No way to read the radio's level found; nothing built.

## 5. How the game lets James take something (the reader, desk work; `engine-research/inbox/2026-12-29-reader-how-a-pickup-is-taken.md`)

- The look ray starts at James's own Camera part and goes where that part points; icon state 1 = near but not looked at, 2 = looked at.
  So our gun at 1 was near enough and NOT looked at, although the pretend head pointed at it `[inferred-static]`.
- Ways to take without a button, none called yet: `SHItemsStatics.RequestCollectItemWithNotify(World, 'Pistol')` (bag plus the note on
  the screen), `James.Items.CollectItem`, or the game's own `TryStartInteraction` with a clean-up call after it.
- Taken = the pickup's own `bWasCollected`, which the save keeps. The reader expected no save row for a pickup made while playing; the
  Vanilla start above shows the save does keep the pickup itself, nameless `[verified-live, n=1]`.
- NEXT launch, in this order: `takecheck.py` at the gun (where the ray really goes), the A button through VR Bench, `takecheck.py try`.

## 6. The second launch (15:16, VR Bench on, the build with the fresh-pickup change)

**The gun `[verified-live 2026-12-29, n=1 each]`:**
- **Taken with the game's own way**: look, A, the game's close-up, Back; `Pistol` and 10 `HandgunAmmo` in the bag, the one on the table
  gone. Then by the robot: drawn at the right hip, EMPTY (it clicks), the magazine by hand (10), the slide, it fires.
- **The syringe goes first.** Every pickup has a big invisible box for "looked at": half 45 x 45 x 100 cm for the syringe, 45 x 45 x 60
  for the gun. The syringe's reaches over the gun's place, so from the desk the game offers the syringe wherever James looks
  (`aimmap.py`, 6 spots); after it is taken the gun is offered. The med box itself opens with the first A.
- The first tries (section 2) also asked `GetItemCount` with a wrong parameter name (it is `ItemDataRowName`), which always reads 0.
  So "the matchbox was not taken either" is NOT shown by them; that the game asked for no pad is.
- **F-778:** in that close-up Quest X did nothing (our layer stayed on its play rules), so Back was dead. Fixed in the build of 15:29 and
  seen working (section 7).
- **F-779:** a new gun loaded by hand is not in the game's own list of rounds before its first shot. The mod now keeps the count itself
  and gives it back at the next draw; seen working (section 7). Not covered: a save made between loading and the first shot.

**The mannequin:**
- The whole shipped line, two minutes at the door with the head turning about: asleep, 0.0 cm moved `[verified-live, n=1]`.
- Woken near the gun it goes for James: scream, two attacks, the first blow after 4.3 s `[verified-live, n=1]`.
- **Killed by the dev command `hit` it is dead but stays STANDING; shot with real bullets it falls and lies** (bones 2 to 10 cm over the
  floor) `[verified-live, n=1 and n=2]`. So the standing corpse of section 3 came from the way it was killed. Kill tests need bullets.
- Named save `sh2-149-shot-dead`: woken at its place, shot dead, the gun taken.

## 7. The third launch (15:31, build of 15:29): the save tests

**Two new ways to test without a restart:**
- `recon/2026-12-29d-wakes-gun-saves/reload.py` / `rounds.py`: the game's own `SHGameInstance.ReloadGame` saves the state and comes back
  from it in **8 seconds**.
- `tools/menuload.py <named save>`: `BackToMainMenu`, the named save over the swapped slots, `ContinueGame`: **23 seconds** instead of a
  100 second restart. Only while saveswap has a swap in force.

**What was shown `[verified-live 2026-12-29]`:**
- Shot dead with real bullets, saved, loaded from disk: **stays dead**, nothing is made (n=2 loads from disk; a round trip more: n=1).
  Its body is not there any more after the load.
- Asleep, saved and loaded, twice in a row: the real mannequin again, asleep (n=2).
- The gun taken, saved, loaded: it does not lie there again (n=3).
- An older save after the kill (`mannequin-room-door`): the mannequin and the gun are there again.
- **F-778 cured:** the med box, the syringe and the gun with Quest A and X alone (A opens, A takes, X leaves the close-up).
- **F-779 was real and is cured:** a new gun, loaded by hand, put away before its first shot, came back EMPTY; the mod gave its 10 rounds
  back, it fired, 9 left, and from then on it is in the game's own list.

**An EMPTY body on our spawner `[verified-live 2026-12-29, n=3 of 3 fresh starts, one of them in Vanilla]`.** Starting the game from a save
made after the kill, the game itself puts its general figure `Monster_CH_C` on our spawner: no model, no mind, 100 health, a body 97 cm above
the place. Loading the same save from the main menu, or `ReloadGame`, does not. A save made while the mannequin sleeps gave none (n=1 fresh
start, n=2 from the menu). Once there it stays, save after save. With the kill's mark set back to 0 our mod even took it for the mannequin:
an invisible one that never comes `[verified-live, n=1]`. **The cause is not known.** That it was our mark (the "most revivals"
number) was written here first and is `[disproved]`: with the mark in another field it came back at the next fresh start (section 9).

## 8. The fourth and fifth launch (15:49 The Twisted Nightmare, 15:57 Vanilla)

- **The mod clears the empty body**: seen at the fresh start (twice in 0.4 s: the spawner made anew was filled once more) and on bodies made
  on purpose with `makeghost.py`, with the mark (nothing stands there) and without (the real mannequin is made) `[verified-live, n=2 each way]`.
- Tried and taken out again: a dead one's spawner switched off (`_Enabled`). The body came all the same (16:01) `[disproved]`.
- **James killed by it** (10 health, one blow): "YOU DIED, press any button to play", A, and it hides again, asleep, the gun lies there
  `[verified-live, n=1]`. Killed by it when the newest save was made after ITS death: it stays dead `[verified-live, n=1]`.
- **Our pickup in Vanilla was not harmless:** it came back nameless, still there to be looked at; after the syringe was taken, A opened an
  empty close-up and gave nothing `[verified-live, n=1]`. `RF_Transient` does not keep it out of a save, `Actor.bSaveGame` off does not
  either on one the save already knew; a destroyed one does stay out `[verified-live, n=1 each]`. The mod now lays a fresh one with
  `bSaveGame` off from its birth.
- One start (15:46) froze at the splash while UEVR was hooking in, before any of our code; the next one went through.

## 9. The empty body cured: our spawner never goes into a save (16:14 to 16:23, b214)

- **Moving the mark did not cure it** (16:11, mark in `Spawn Death Type`: the body was there again). Fresh starts with it: 5 (one of them
  in Vanilla, 15:57); without it: saves in which the mannequin had never been awake. Cause not known `[hypothesis: from the
  second session on our spawner has a guid, the game then stores its figure too and brings it back by the general class]`.
- **The cure takes the thing away it needs:** `Actor.bSaveGame` off on the spawner before its birth is finished, so no save has it; a
  spawner found on the place comes from an older build's save and is destroyed with its figure. The KILL is kept by a mark of its own:
  an empty pickup (`ItemBase_BP_C`, no row) 500 m under the world, on a spot computed from the id (PL-001: 100, 0, -50000). The game
  saves such a thing with its exact place. `src/places_mark.cpp`, `placemark.h`; `reset` takes the mark away.
- `[verified-live 2026-12-29]`: the untouched room's save (older build's spawner in it): spawner replaced, one mannequin; shot dead with real
  bullets: mark set; `ReloadGame`: mark there, nothing made (n=3); fresh start, The Twisted Nightmare: nothing of ours but the mark, no
  body, the gun does not lie there (n=1); fresh start, Vanilla: the same (n=1); an alive save loaded in Vanilla from the main menu:
  nothing at all (n=1). NOT shown: a fresh Vanilla start from an ALIVE save (only the menu load).

## 10. The magazine nobody saw (F-780) and James's eyeballs (F-781)

- **The magazine in the left hand was invisible at 3 of 6 reloads** `[measured, today's logs]`: `make_hand_mesh` gave up when the game's
  ammo BOX model was not in memory, though the box is only the unseen carrier. Now the carrier goes without a model. Checked in the
  failing case (box not in memory, fresh start and after a load): seen, against a picture of the same hand empty (`magpair.py`)
  `[verified-live, n=2]`.
- **Tefa, at the monitor: "i saw James eyeballs show up on the monitor just now".** After EVERY load they floated in view for one second:
  the body step asked whether the eye bones are hidden while the neck above them was still hidden (a bone under a hidden one answers
  "hidden"), then showed the neck, and the eyes with it; the next step a second later hid them. In the kept logs: about 150 times "body
  fix 1: 16", then "2: 4" (the four eye bones). Now the neck first: "1: 20" and nothing after it (18 loads). `eyesweep.py`: shown on
  purpose they are seen when James looks straight ahead; `eyeburst.py`: 25 pictures from half a second before to 1.8 s after the step, in
  that direction, none `[verified-live, n=1 series]`.

## 11. A crash at a load (F-782), found while checking the eyes

- Loads one after another (`loads.py`): **3 crashes in 14 loads**, always 1.0 s after the shadow body is made, on the first `SetMaterial` of
  the head (game +4837518, then the game's own tick at +4CA1EB3). Before the eye step, so the new order was not it.
- Cause: `shadows.cpp` kept the ADDRESS of the game's invisible material and asked only whether something lives there. After a load
  something else can: seen on the cured build, a cutscene's light section and a Lying Figure's wire material `[verified-live, n=2]`; both
  loads went on. Held by its name now (`ue::Held`). 18 loads without a crash.
- Mine to own: at the cured build's fifth load another exception came and I called the cure disproved for a few minutes; it was a
  different place (+2D26236) and the game had survived it. (Three old copies of `guard.py` were still running through all of these loads, reading
  James's health five times a second through the connector: they may well be what F-783 was this time; they cannot be the crash, whose
  cause was seen by name. `guard.py` now stops with its game, and an older copy stops when a newer one starts.) It is F-783, seen in 6 of 451 kept logs since 2026-12-04.
- The start script hid a failed install (a crash reporter window held the file): it now stops there (`cmp` of built and installed).

## 12. Where it stands

Installed: **b215** (The Twisted Nightmare). 42 desk tests pass. Not worn by Tefa. Open questions for the wear: from the gap the gun and the
mannequin are only 3.5 degrees apart; outside a fight the syringe has to be taken before the gun (its box covers the gun); the gun comes
empty with 10 rounds in the bag; its body is gone after a load. Not looked at: the radio, a hiding pose, the mark on the map.

## 13. Tefa's answers, 17:2x, and the gun loaded with seven (run in section 14)

- **The gun: "loaded with 7 bullets".** Two words on its line now: `loaded=7` (in the gun) and `rounds=0` (into the bag). Way: the keeper of a never-fired gun's rounds
  (F-779, `loadedrounds.h`) is told "the pistol comes with 7" when it is taken; at its first draw, empty and not in the game's list of fired guns, it gets
  them. Said again for every new James who owns it, so a save before the first shot does not leave an empty gun and an empty bag. A gun fired once is never
  refilled. 42 desk tests pass (nine new checks) `[compile-verified]`. Known gap: seven taken out by hand, then a save and a load before any shot: seven again.
- **The body after a load:** answered with an idea: killed enemies melt into goop and sink into the floor (`SH2-196`).
- **The cutscene start:** the game's own fade to white stays where it has one, "like when meeting Angela for the first time" (SH2-092); black elsewhere.
- **The gun before the syringe:** my question was not clear; asked again in other words. The wear (SH2-149, SH2-151, SH2-193): "need to check".

## 14. The seven bullets run; the radio scene's end measured; NVIDIA's text (17:33 to 17:45, pretend headset)

- **The gun loaded with seven: PASS** `[verified-live 2026-12-29, n=1]` (`sevens.py`, The Twisted Nightmare): taken with A/X, 0 rounds in the bag; first draw 7; put away
  and drawn 7; saved and loaded before the first shot, drawn 7; shots 6 to 0, the game's own ammo answer the same in all 17 checks; emptied, saved, loaded, drawn: stays 0.
  Not tried on this build: Vanilla.
- **Tefa, 17:30: our black covers the switch ALWAYS, also where the game fades to white; the end of a cutscene as short as still hides the glitch** (SH2-092). His own run of
  2026-12-28 23:33: play handed back 16.877, the switch done 17.076 (0.2 s), black until 18.938, then 1 s of fading in = **3.0 s from getting James back to a clear picture**
  `[measured, n=1]`. The same on the pretend headset today: stop 05.615, the fade in starts 07.661, clear about 08.66 `[measured, n=1]`. The parts: `CUTSCENE_END_HOLD_S` 2.0
  and `CUTSCENE_END_FADE_IN_S` 1.0; before the stop another 1.5 s of black (`CUTSCENE_FADE_LEAD_S`) over the scene's own last pictures.
- **James's facing after the radio scene (SH2-197)** (`radio.py`: the scene played again by its own `Activate`, its once-only mark lifted in memory; from
  `first-encounter-autosave-a`): through the whole scene James, his root and the control stand at yaw -90, and the first Lying Figure is at bearing -88, 670 cm away: **the game
  itself puts him facing it**. At the hand-back all three read 0: the armchair `[measured, n=1]`. The scene's own settings: `TeleportTarget` at yaw -90 but
  `bTeleportPlayerAfterCutscene` false; `bResetCameraToDefaultRotation` true. Who writes the 0 is not known yet.
- **NVIDIA's text (F-784, SH2-199):** the 310.7.0 file put in on 2026-12-28 is NVIDIA's developer copy (69,725,808 bytes, holds the sentence). The release copy of the same
  version came from NVIDIA's own kit on GitHub (tag v310.7.0, folder `rel`; 58,977,904 bytes, its git number the same as on NVIDIA's page, NVIDIA's signature, Windows'
  scanner found nothing, the sentence is not in it; sha256 be6e434a94ca). It lies in the holding folder, NOT installed `[measured]`.

## 15. James's facing, the short end, the med box (b216, 17:45 to 18:15, pretend headset)

- **Why James faced the armchair (SH2-197): the pack's own turn** `[verified-live 2026-12-29, n=3]`. `main.lua` keeps its own sum of the right stick's turns (`status.turnStep`) and writes
  it over the game's direction every frame outside cutscenes. So after EVERY cutscene James faced where he had faced before it: turned to 111 before the scene, -90 all through it
  (the enemy at -88), 111 after it; 0 before, 0 after; head turned 40 with it, 71. Cure: at a cutscene's stop the mod tells the pack (`sh2vr_face`), and the pack takes James's own yaw
  plus the head's as its new sum. **10 ends run, 10 times -90** (head 0, 40, -30, 15; stick turned before or not; with and without our black) `[verified-live, n=10]`.
- **The end (SH2-092), filmed at 60 pictures a second** (`endfilm.py`, sheets of every frame). Without our black the switch shows 0.35 to 0.4 s of rubbish: James from behind, the
  armchair flat, a zoomed lens, no hands. Lead 0.2 s was too tight: in 1 end of 3 the injector kept showing the last half-lit picture for 0.25 s while it rebuilt its view. Now the black
  begins 0.35 s before the stop, the switch waits for 6 fully black frames, 0.2 s of black after it, 0.3 s of fading in. **6 of 6 ends clean: 0.45 to 0.47 s of black, clear 0.25 s
  later** `[verified-live, n=6]`; before: 3.0 s from getting James back to a clear picture. `sh2vr_cuttune.txt` ("lead=0.35 hold=0.2 in=0.3") changes the numbers without a build.
  A real headset draws fewer pictures a second than the pretend one: not seen there yet.
- **The start:** always our black over the switch; where the game has its own light fade in, the picture then comes in from that light. In the first build an empty colour (white by
  default in our code) was taken for such a fade in EVERY scene: a white flash at the radio scene's start, my slip, seen in the film and cured (`NO_LIGHT`); three starts filmed since, no
  white. The start through the game's own fog grey: section 16.
- **The med box (SH2-198)** is one actor of the game's (`ItemsContainer_FirstAidKit_BP_C_2`, at -10038 30717 93, facing -100); the syringe hangs on it and goes with it. New kind of line in
  `sh2vr_places.txt`: `what=move`, with `was=` (where the game has it) and `where=` (PL-003, now -10048 30750 93: the desk's far end, 65 cm from the mannequin). Moved at the start and
  at each load `[verified-live, n=3]`; seen in a picture on the desk, clear of the gun. The gun is offered first when James looks at it.

## 16. The foggy start, the loads, Vanilla; b216 saved and installed (18:15 to 18:33)

- **The game's own fog fade in after our black** (three scenes of `Lv_EastCity_06_Logic`, James taken there, `greystart.py`): black over the switch about 1.15 s, 0.2 s into the game's grey (0.19 0.20
  0.20), then the picture comes in from it `[verified-live 2026-12-29, n=3]`. The first film had the grey in one frame BEFORE our black (1 start in 3): the tick after the camera cut did not set
  the black again while the game's fade track set its own. Black is set in that tick now, and the switch waits for 6 black frames at the start too (0.5 s at most, both ends):
  3 of 3 clean. Angela's own scene uses the same grey `[inferred from its log]`, it was not played.
- **A scene that stops dead** (as a skip does, `cut` in `endfilm.py`): 4 of 4 go black at once and come back clean; the last picture before the black is drawn half as big again for 1 or 2 film
  frames (n=3 of 4). Left alone: a real skip is dimmed by then. A second try of the radio scene after such a stop did not start (its player keeps thinking it runs): one per load.
- **Loads (SH2-200):** every load turned James to yaw 0, whatever the save held (176 to 0, 112 to 0) `[verified-live, n=2]`: the pack's own sum was empty after a load and read as 0. No sum = James's own yaw
  now. 129, -119, -81 (head turned 35) kept over three saves and loads `[verified-live, n=3]`. Whether SH2-104's shoulders (90 degrees off after a load) change with it: not looked at.
- **The med box:** from in front of the gun: A takes the gun, A opens the box, A takes the syringe; box, gun and syringe the same after a save and a load `[verified-live, n=1]`. Which one is offered
  follows the look; only from right in front of the box (y 30735 and up) is the box offered while James looks at the gun (`offermap.py`).
- **Vanilla:** box at the game's own place, no gun, no mannequin, no line of the list in the log; facing and the short end work there too (2 of 2) `[verified-live, n=1]`. The box's new place is kept by the
  save itself: a Twisted Nightmare save opened in Vanilla would have it at the desk's far end `[inferred]`.
- 42 desk tests pass. Not seen: the opening cutscene's end, Angela's scene, a real headset's frame rate, Tefa's own eyes.

## 17. NVIDIA's text gone: the normal DLSS file is in (19:02 to 19:08, Tefa: "15 yes of course")

- The developer copy (69,725,808 bytes) went out and is kept aside; NVIDIA's normal copy of the same 310.7.0 (58,977,904 bytes, sha256 be6e434a94ca) is in. The running game holds exactly that file
  `[measured]`, and our setting still puts the picture model to 11 at the start (the mod's own log).
- **The text is gone** `[verified-live 2026-12-29, n=1]`: the same scene filmed with both files; with the old one a row of small text stands at the bottom right of each eye, in play and in the cutscene; with the
  new one nothing (`dlsstext.py`, `f784-compare.jpg`). A plain picture from the connector does not show that text even with the old file: only the film of both eyes does.
- The frame cost of the normal copy was not measured. The installer (SH2-173) must fetch the normal copy: NVIDIA's kit on GitHub, tag v310.7.0, folder `lib/Windows_x86_64/rel`, never `dev`.
