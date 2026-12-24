# 2026-12-17 (night): the pretend headset after Tefa's wear: the pop-in, the worker way, the vault hand-back (b088)

Build PC, /lm, started on Fable, finished on Opus, Tefa asleep. The pretend headset (OpenXR Simulator), frames by its
own recorder (every frame, judged against 72 Hz). 01:36 to 02:20. Recon files: `dev-archive/recon/2026-12-17-loading-hitch/`.

## 1. Driving James in VR: what reaches the game and what does not

The first run (save `town-start-big-map`, b087) stood at the big map for 25 minutes and nothing moved James: the
connector's pad stick and buttons (START did not pause), the connector's keys (`/api/input/key` only TAPS, whatever
`eventType` says), keys posted to the window and held 2 s, and the game's own `AddMovementInput` with bForce: 0 cm every
time `[measured, n=12 tries]`. The camera stood still facing the map, 1.45 m behind the pawn. The game was still at
PRESS ANY BUTTON TO PLAY with the world drawn behind it (KNOWN.md says so since 2026-11; it caught this session again).
Neither Enter (the connector's, or posted to the window) nor a pretend-controller A press through the simulator's
command file passed it.

What works `[verified-live 2026-12-17, n=1 start]`: VR Bench switched on before the start (`vrbench.py start <the
game's exe path>`; the project name is not enough, lanes.conf has no exe for it), then ONE right trigger pull through
VR Bench's input file passes the prompt, and VR Bench's left stick walks James (2.2 m in 2 s). The right stick turns the
view (snap or smooth: the turn stays, so a later "face the spot" by the pawn's rotation is off by it). New helpers:
`vbwalk.py` (trigger, stick, release), `vbhitch.py` (out and back along the view, places every 0.5 s), `heldkey.py`.

So **the glide and A/B readings of the first run (glide.py) were taken at the play prompt**, not in play: kept for the
record, not used for any decision below.

## 2. The slow frames while moving [ID SH2-064] [ID SH2-015]

In real play, a puddle street near the town start (the view Tefa described: puddles, a power pole):
| run | ground | CardCapturesPerFrame | frames over 13.9 ms | worst |
|---|---|---|---|---|
| walk, 2 passes | mostly new | 300 (b087) | 3.4 % | 28.6 ms |
| run, 2 passes | partly new | 300 | 2.0 % | 32.9 ms |
| run, 2 passes | the same | 150 (the game's) | 0.9 % | 32.5 ms |
| run, 2 passes | the same | 300 | 0.8 % | 26.7 ms |
`[measured, n=1 each]`. The refresh setting makes no difference (300 / 150 / 300 = 2.0 / 0.9 / 0.8). The slow frames
are spread over both passes of a run, not on the first only, and they fall as the same ground is covered again.
Standing untouched for 3 minutes: 0 hitches, 0.15 % over budget. The plugin's `stall:` lines (over 100 ms) came only
while the connector was being used for object scans in the first run (box checks: `objects_by_class`), never during
the walks: the measuring tools must not scan objects while timing.
`[hypothesis]` a first-visit cost: something prepared the first time it is seen (graphics programs, the reflected
scene's cache). Tefa's "a reflective part on a road changes" fits the reflected scene filling in. Not settled.
NEXT: the same walk on fresh ground with the engine's shader-compile / PSO cache counters, and each slow frame put on
the map by time.

## 3. The worker way [ID SH2-049]

`ab.py 3` in real play on that street: inline 11.10 / worker 11.60 / inline 11.17 and twice more: **saves -0.47, -0.40,
-0.45 ms** `[measured, n=3]`, the same as 2026-12-11. Off by default stays. The why is still open (FABLE).

## 4. The vault hand-back and the crawl height [ID SH2-008], b088

Tefa, worn b078: the end "teleports camera back to me, instead of doing it as smoothly as the beginning"; "when
crawling, camera should be about 7 cm higher". The kept logs: the arm's end was 26 to 39 cm from the eyes at the end of
every move and the glide began at once (0.0 s wait), over 0.35 s `[read, n=11 moves]`. Built (traversalview.cpp):
- the glide back takes **1 s** (`TRAVERSAL_VIEW_RETURN_BLEND_S`; `sh2vr_traversal.txt` 6th number, hundredths of a second);
- a crawl lifts the eye point **7 cm**, faded out over the glide back (`TRAVERSAL_VIEW_CRAWL_LIFT_CM`; 7th number, cm);
- proof line: `the hand-back: the view moved N cm in the last step` when the part goes back on its arm.
Compiled, installed as **b088**, the log at start confirms "takes 1.00 s; a crawl lifts the eye point 7 cm"
`[verified-live 2026-12-17]`. NOT run through a move: at the room-after-garage save the squeeze 5 m away did not start
from VR Bench's A (the mod saw "pressed: Quest A" four times); the view faced a wall, then a door frame, because of the
earlier stick turn. A crawl spot there is disabled by the game at that point of the story.

## 5. The pad box [ID SH2-062]

0 boxes in about 40 minutes of two runs, with connector stick commands, VR Bench sticks, and Tefa's real pad plugged in
at 01:45 (one pause then, and UEVR's "spoofed gamepad connection" line). The reader's study:
`engine-research/readers/2026-12-17-reader-pad-box.md` (UEVR keeps the fake pad only while a VR button or stick was used in the last 5
minutes; the cure is to hold the slot "connected" in our XInput callback, behind a switch, with a counter).

## 6. Power lines [ID SH2-065]

Read live: the cables are merged static meshes (`SM_MERGED_CableConnect_BPnn`, StaticMeshComponent) with distance-field
lighting, ray tracing, reflection captures and shadows all ON `[verified-live 2026-12-17]`: nothing is switched off;
they are too thin for the rough reflected scene. The reader's study and order of tries:
`engine-research/readers/2026-12-17-reader-power-lines.md`.

## 7. The board

The reader audited every row (`engine-research/readers/2026-12-17-reader-board-tidy-plan.md`). Done tonight: 67 older headset rows put
on hold (nothing closed by that); answered rows closed with Tefa's own words through featureid.py; the live list for this
game is 5 tests. One mistake of mine: closing the b078 row (SH2-008) also closed the older polish row of the same
feature; it is back as the b088 row.
