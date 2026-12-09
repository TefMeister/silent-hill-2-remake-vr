# 2026-12-10: vaults, squeezes and crawls ride James's head (b067 to b078; /lm, Fable, pretend headset then worn)

Rows `[ID SH2-008]` and `[ID SH2-034]`. Session 2026-12-09 22:52 to 2026-12-10 00:30. Tefa came to the PC early on, drove
the pad himself on the pretend headset, then wore the headset from b072. Installed at the end: **b078**
(`builds.py restore silent-hill-2-remake-vr 78`; back to the evening's start: 66).

## 1. What Tefa said, worn (b072 to b078)

- b071, at the monitor: *"it feels really good on the monitor, let me try it in headset too"*.
- b072: *"there is this flash of light when i press A to vault/squeeze/crawl, then the actual going through is pretty
  good. the camera was not pulled away anymore. when vaulting, the camera and James now go in the direction where i
  look before vaulting, which means also through a wall"*; *"there is also like a pink/purple flash of light that fills
  the room"*.
- b074/b076: *"the crawl and squeeze work really well now, only thing when squeezing through, camera goes through the
  left side of the wall a little"*; then on b076 *"2 all good"* (the wall).
- b077: *"1 white flash gone, purple too! 2 still see james for a few frames then it glichily gives the camera back to
  me 3 yes all good 4 all good"* (3 = the look-at turn after the street cutscene, 4 = a vault); *"can James body be
  removed from the squeeze and just arms left for the duration of any vault?"*; *"can we turn off the Ghostin Fix? i
  just did and it looks fine for now"*.
- b078, the last word: *"the vaults are really good now! only thing still needs polish, if possible, is the end of the
  vault teleports camera back to me, instead of doing it as smoothly as the beginning of the vault. when crawling,
  camera should be about 7 cm higher, it is super close to the floor right now. after the cutscene i can still see
  James for a few frames, then the camera gets given back to me and then in a second or so, there is like a glitch
  where the camera gets fully given back to me, after that it's ok. the 2 pictures in one problem still persists, i'm
  playing on VD ultra preset and it still comes and goes."*

## 2. What is in b078

| piece | file | state |
| --- | --- | --- |
| The view sits between James's eye bones (`eye_l`, `eye_r`) for the whole move: his camera part (`Camera`, on `SpringArm`) is cut loose (`SetAbsolute` location) and placed each frame, put at the eyes in the same tick it is cut loose | `traversalview.cpp` | `[verified-live 2026-12-09/10, n>30 moves]`: the game's own camera within 4.2 cm of the eye point one frame later, every move; worn: "really good" |
| In a squeeze the view sits 70 % of the way from the eyes to the actor's place, sideways only | same | worn: the wall "all good" `[reported, Tefa, n=1 session]` |
| The body invisible for the move (`SetVisibility(false)`, `VisibilityBasedAnimTickOption` 0 for its length), the VR arms kept | same | `[verified-live 2026-12-10, n=7]`: visible 0 then 1 read back, James still carried through; worn: no complaint |
| After the move the view glides from the eyes onto the arm's end (`SpringEndpoint`) in 0.35 s | same | runs (arm 18 to 46 cm away when it begins); worn: **the end still "teleports"** (open) |
| A spot is closed for 1.5 s after its move (`SetUnavailable`) | same | unavailable 1 then 0 read back `[verified-live, n=9]`; built on a misreading (see 4), harmless, kept as worn |
| The look-at turns: let through, then `ResetLookOperation` asked as the OUTER of the turn's handle (`LookOperation.OperationEvents`, an `SHOperationEvents`) | `firstperson.cpp` | `[verified-live 2026-12-09/10, n=5]`: "answered yes to WoodenDoorLFEvent_BP_C_1"; worn: "yes all good" |
| The pack's turn-James-to-the-view snap stands down while a move plays | `main.lua` (our patched copy) | worn after it: no more "through a wall" `[reported, n=1 session]` |
| After a cutscene the flat screen waits until the game's camera is at rest and near James, 2 s at most | `cutscreen.cpp` | the wait ran its full 2 s (the nearness never read true in the headset); worn: **still sees James, then a glitch a second later** (open) |
| The Ghosting Fix is no longer switched on 20 s after the start (`GHOSTFIX_AUTO_ON` false) | `settings.h` | as Tefa set it by hand |
| The elbow version of the sleeve rule, OFF (`sh2vr_sleeve.txt` numbers 9 to 13) | `sleeve_math.h`, `sleeve.cpp`, `ik.cpp`, `tests/sleeve_test.cpp` | `[compile-verified]` + its own test (a wrist bent 90 degrees sideways comes down to 65; never worse; no jump); in the build since b067, "measured only" lines in the log; **not switched on, not worn** |

Switch file `sh2vr_traversal.txt` in the profile (read each second): `mode body arms noanim squeeze%` = `2 1 0 0 70`.
Mode 0 the game's view, 1 the camera part left on its arm, 2 the head ride.

## 3. Facts about the game found on the way

- **Traversal spots** are actors under `Class /Script/SHProto.SHTraversalBase`; the blueprints seen live:
  `Obstacle_Base_Vault_BP_C`, `Obstacle_Base_Crawl_BP_C`, `Obstacle_Base_Squeeze_BP_C`. Each has a
  `TraversalObstacleComponent` (`SHTraversalObstacleComponent`): `Type` (1 crawl, 2 squeeze, 3 vault, 4 climb),
  `IsEnabled`, `IsUnavailable`, `SetUnavailable(bool, Object)`, `RequiredDistance`, `RequiredViewDotProduct` 0.5,
  `AutoInvokeMaxDist2D` 70, `CameraAnimationAbove/Below`. Most window vaults read `enabled False` until their glass is
  broken. James's own part: pawn field `Traversal` (`CurrentlyPlayingTraversal`, `ManagedTraversalComponents` = the
  spots near him) `[verified-live 2026-12-09]`.
- **Where:** the town start save, then south: the crawl is the garage door at about (-7305, 31050), the squeeze right
  after it at (-7906 to -8081, 30860); a fence vault at (-9349, 41485). The short street cutscene fires at
  (-2799, 40156) and the scripted look-turn (`WoodenDoorLFEvent_BP_C_1`) about 25 s of walking later.
- **Every one of them starts a camera animation** (`SHCameraAnimationExecutive`) that takes the view; `firstperson.cpp`
  hands it back (1 hand-back each, held, n>30). Taking the animation OUT of the spot (emptying the two soft references
  in `CameraAnimationAbove/Below`: the class at +0, the asset at +48, each 16 bytes of cache, then two 8-byte names)
  works without a crash and stops the take-over, but is switched off: it was built against the flash, which was ours.
- **With the game's own view** in a move the camera sits about 2 m behind James (its arm goes long) and passes through
  the wall: Tefa's first clip. That is why the "glide" (mode 1) was dropped for the head ride.
- **James's skeleton has eye bones** (`eye_l`, `eye_r`, also `cam`, `parent_cam`, `head_bn`); 388 bones.
- **`LookOperationLoc` returns an object** (the handle). Skipping the call from a hook leaves that return unset and
  **froze the game** within 0.3 s the first time one came `[verified-live 2026-12-09 23:08, n=1]`. `ResetLookOperation`
  answers only to the object that asked; the handle is created inside that object, so its outer is the asker.
- **The pack turns James to the view's yaw every tick** (`applyFaceAwayFromCamera`, main.lua); through a move that
  bent his path to where the wearer looked.

## 4. Mistakes of mine tonight, for the record

- The **white frame and pink light** at a move's start (b071 to b073) were mine: cut loose, the camera part read its
  place on the arm (0, 0, 0) as a place in the world for one frame, far outside the town. I first blamed the game's
  camera animation and took it out (b073); the fix was one line (b074).
- I read Tefa's own back-and-forth squeezing as **"the squeeze runs back by itself"** and built the 1.5 s spot closing
  on it (b077). He was testing. The watcher's samples had 5 s holes; I should have asked first.
- My teleporting put James **half inside a shop wall** before Tefa took the pad.
- **Every recording was cut at 17 s** by Lanes' recorder (a 26-letter program name read as "game gone"); found only
  after three of his clips. Fixed locally, on FAULTS.md.

## 5. Open, for the next session (all `[ID SH2-008]` unless said)

1. **The end of a move "teleports" the camera back.** The 0.35 s glide runs, but the move's end is detected 0.15 s
   late and the arm's end is itself still travelling. To try: a longer, eased glide (0.6 to 0.8 s) that starts when
   the traversal ends and chases the arm's end as it moves; the log's "the way back" line gives the distances.
2. **Crawl: the view about 7 cm higher** (a per-kind lift on the eye point; kind 1).
3. **After a cutscene:** he still sees James for a few frames, then gets the camera, then a glitch about a second
   later. The flat screen already waits 2 s, so what he sees comes AFTER it goes off: most likely the pack's own
   cutscene-end steps (its body/head show and the camera centring) running late. Not measured. First: the plugin's
   and the pack's lines around "cutscene ended" with frame times, and a clip (the automatic recorder loses exactly
   that moment: FAULTS.md).
4. **The double picture comes and goes** on Virtual Desktop Ultra (`[ID SH2-045]` / `[ID SH2-042]`): untouched tonight.
   The Ghosting Fix is off now; whether that changed it is not known.
5. **A memory spot** ("glimpse of the past") has still not been run. Classes: the reader's note in `inbox/`.
6. `[ID SH2-034]` the elbow rule: on Tefa's hand, `sh2vr_sleeve.txt` = `0 30 70 0.85 50 110 0.9 1 1 35 75 0.8 60`
   for the elbow alone with the log line.

Kept: `dev-archive/recon/2026-12-09f-first-person/` (watch.py = the hands-off watcher with the camera trace, launch.py
`[headset]`, q.py, spots.py, traverse.py, the kept log lines, trace.tsv). Tefa's clips: the videos-to-edit folder,
`tefa-clip-b070*`, `b072-headset*`, `b073-headset*`.
