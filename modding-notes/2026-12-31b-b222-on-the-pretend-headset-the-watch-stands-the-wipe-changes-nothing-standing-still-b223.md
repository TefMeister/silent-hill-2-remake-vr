# 2026-12-31, /lm (Fable, the PRETEND headset; Tefa: "pc all yours", no headset connected): b222 run, the reader's review, b223 and b224; b224 is installed

[ID SH2-145], [ID SH2-204], [ID SH2-082], [ID SH2-091]. After note `2026-12-31` (the reading, b222 built). One run of b222 of about 12 minutes from the named save
`room-after-garage` (saveswap; Tefa's saves back, 14 files the same by hash), closed by its own quit. Tool: `dev-archive/recon/2026-12-31-b222-on-the-pretend-headset/wipeab.py`.
The run's log is kept outside the repo (the local work folder, `sh2-082-now/logs/2026-12-31-1600-b222-pretend-headset.txt`).
**Every number here is from the pretend headset**, which has missed lighting faults before: none of it says what the lens shows.

## 1. The crash watch and the higher guard stand (SH2-145) `[verified-live 2026-12-31, n=1 start of b222]`

- "tickguard: standing at 12 of 12 tick entries", "modewatch: on: the hook on the scripted actor removal is set", and the game mode is named for the menu's world
  (`MainMenuGameMode_BP_C`) and for play (`PlayGameMode_BP_C`, flags 0x00000048).
- James in play, standing, about 12 minutes = some eleven clean-ups: no "MARKED FOR REMOVAL", no "FIELD IS EMPTY", no "REFUSED", no tick left out, no crash. So the
  guards do no harm in ordinary play; the loss itself did not come (it never has in every run), so **who removes the game mode is still not known**.
- Next: it is in what Tefa wears (b223, section 5). The next loss writes its own answer (the table in note `2026-12-31` section 9).

## 2. The bounce-light wipe: it works as built, the log proves the reading, and standing still it changes nothing (SH2-082)

- Levels 1, 2, 3 switched on live, then off: "9 / 24 / 30 of the bounce light's 30 making calls stood in", no crash, no picture "left alone" (every format was one it knows),
  "OFF ... every making call put back" `[verified-live, n=1 start, each level twice]`.
- **The log's own picture lines confirm note `2026-12-31` section 2** `[verified-live, n=1]`: every full-size picture is 1936 x 1064 while one eye is 968 wide; the probe
  sheets are 61 x 51 where one eye needs 31 columns. Each eye's pictures are sized for both eyes.
- **Standing still by the garage's wall, the wipe changes nothing** `[measured, pretend headset, 2 rounds of off / 1 / 2 / 3 / off, 16 pictures of both eyes a state]`: the averaged
  picture moves by 0.07 to 0.14 levels of 255 against "off" (worst 1 %: 0.5 to 1.2), which is what two takes of the SAME state differ by (0.06 to 0.16; 0.4 to 1.4) and what
  "off" differs from "off" by (0.10 to 0.13). The share of the picture lit differently in the two eyes stays 0.5 to 1.1 %.
- So with James standing, nothing reads the leftovers. **Not measured: while walking, the first seconds after a door, and the white dots** (the burst tool asks for the
  real headset's picture size and does not fit the pretend one's 1936 x 1584: "the asked part does not fit"). Those are where Tefa sees the faults.

## 3. One far-light store for both eyes: it runs, and two things in it are not right yet (SH2-091)

- `sh2vr_farshare.txt` 1: "standing at 4 of 4 calls", "ON (1)", thousands of lists changed (7,092 in all), no crash, switched off and on again live; the picture at this
  place does not change (moved 0.06 to 0.08, the floor) and the eyes differ as before `[verified-live / measured, pretend headset, n=1 start]`. Frame time: a bump of 1 to 2 ms
  for some seconds after each switch, then as before (11.3 to 11.6 ms).
- **"0 grids kept" in the whole run, and the two records' frame counts read 45135 / 45134, 45956 / 45955, 50225 / 50224, 53028 / 53027: the left one always one ahead**
  `[measured, n=6 readings]`. Either the two records really count one apart, or the game thread reads them in the middle of a frame. If they are one apart at the update,
  entries stamped by one eye look a frame old or a frame early to the other: the reader's finding 1.
- The place where sharing has to prove itself, the flower shop's corner pane, was not reached: there is no named save there and its height is not in the notes.
  **Next: a named save at that pane**, then off / 1 / 2 / off with `wipeab.py`.

## 4. The reader's review of b222 (static, the program file read beside the source) and what was done `[inferred-static]`

| the reader found | done in b223 |
| --- | --- |
| farshare lets a steady difference of one frame count through, and then works against itself (entries are stamped with the ASKING eye's count) | the render thread now asks in the very frame whether both records are still eye records and count exactly alike; if not, each eye uses its own store that frame, counted in the 10 s line. The grids' "placed this frame" uses the left record's count for both eyes |
| bouncewipe (and reflwipe since b113) ask for memory while every other thread stands still: a thread holding the heap's lock would freeze the game for good | room for the list is taken before any thread is stopped |
| farshare trusts the two record addresses for up to a second | the same in-frame check reads both records' function table first |
| modewatch counts our own removals as scripted too; it does not say whether the three protected kinds were found | the line says so; the start line names the three kinds found or not |
| the wipe's pass kind is fixed at 2 where the engine hands its own wipe a variable one | open: the reader is reading where that byte comes from |
| checked and found right: the handle request's layout, the seven and four arguments of the two stood-in routines, the list's layout, the float in the tick stand-ins, all four call patches inside one cache line | nothing to do |

The reader's second answer `[inferred-static]`: the record's frame count is raised in ONE place, 0x14386A4D9 (the renderer's set-up of each view before visibility), once for each
view that is in the drawn frame, and not while the world is paused; two records differ for good after any frame that draws one eye alone (flat frames before the two eyes
start, a one-view screen). And the wipe's pass kind: the bounce light is handed 2 by its ordinary caller (0x1434837BF) and 4 only on the async road, which needs
`r.Lumen.DiffuseIndirect.AsyncCompute` not 0 (it is 0 by default and in our list of live settings): the fixed 2 is right as things stand.

## 5. b223 installed `[compile-verified, 47 test programs pass; one short start: see the board row]`

b223 = b222 + the fixes of section 4. Switches off without their files, so the picture is b221's; SH2-145's watch and guard are on. Back to b221: `builds.py restore
silent-hill-2-remake-vr 221`. With the strict rule of section 4, farshare will refuse to share for as long as the counts read one apart in the frame: that refusal is the
measurement (its line says how often), and the reader's answer decides the cure.

## 6. b224: the two eyes' frame counts are brought together `[verified-live 2026-12-31, n=1 start, pretend headset]`

- farshare now sets the RIGHT record's count to the left one's before a shared update when they differ (both have had the frame's raise by then), instead of refusing.
- One start of b224, `sh2vr_farshare.txt` 2 for 40 s: "frame counts 6021 / 6021", then 6918 / 6918, 7819 / 7819, 8719 / 8719; "5398 grids kept" for 2,699 lists (two stores, each
  placed once a frame); frame time 11.1 ms on and off; closed by its own quit. In THIS start the counts were alike from the beginning, so the setting-alike step itself did
  not have to act ("0 time(s)"): it is built and not yet seen working. In the b222 start of the same day they read one apart six times out of six: it differs from start to start.
- b223 had its own short start before (in play, the game mode named, one clean-up passed, own quit).
- **b224 is what is installed.** Its picture is b221's with no switch file; back to b221: `builds.py restore silent-hill-2-remake-vr 221`.

## 7. Not established

- Anything about the lens: the real headset was not connected.
- The wipe while walking and after a door; the white dots; the pane.
- Whether the records' counts differ at the update itself.
