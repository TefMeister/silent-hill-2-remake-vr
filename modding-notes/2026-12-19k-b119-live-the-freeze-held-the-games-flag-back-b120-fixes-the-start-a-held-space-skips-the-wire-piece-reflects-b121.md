# 2026-12-19, /lm (Opus): b119 live, the freeze held the game's flag back; b120 fixes the start; a held Space skips; the wire piece is in the reflection, hidden too (b121); the last gameplay frame frozen, a switch (b122, not run)

[ID SH2-078], [ID SH2-065]. After note 2026-12-19j. Real headset lying on the desk for the cutscenes (nobody wearing
it), the pretend headset for the wire piece. Installed at the end: **b121** (b120's cutscene start + the hidden piece
fix). Evidence: `dev-archive/recon/2026-12-19k-b120-cutscene-start-wire-test/`.

## 1. b119 live: the end works, the start does not `[verified-live 2026-12-19, n=1, real headset on the desk]`

New Game, the opening, no connector questions in the cutscene (F-487). All six `cutevent: hook on ... set`.

- **The start:** camera cut, BLACK NOW, the sequence frozen 0.03 s later. Then nothing for 1.6 s, and the give-up
  line "black for 1.6 s from a camera cut and the flat screen did not come on (the game's flag 0)": the sequence played
  on, *then* the game's flag came on (the cuttrace line "+0.00 s since the flag became 1" in the same look), then the
  old fade-to-black path, the switch, 1.03 s of black. **The game raises its cutscene flag only once the sequence
  plays, so the freeze held back the very flag the switch waited for.** About 1.5 s of the cutscene's start went by in
  the black; the eye pictures show the first shot gone by the fade-in.
- **The end:** "1.50 s left: black now", stop / finished with BLACK NOW, the flat screen off, 1.51 s, back in. **No
  settle line.** As designed.
- Nine camera cuts in the cutscene, no crash (F-487 not seen; n=1).

## 2. b120: the frozen first frame counts as a cutscene `[verified-live 2026-12-19, n=1]`

`cutscreen.cpp` tick: while the sequence is frozen after a cutscene camera cut (`StartBlack` or `Holding` with the
frozen player held), it is a cutscene by our own word; for up to `CUTSCENE_FROZEN_GRACE_S` (2 s) after it plays on it
still counts until the game's flag comes on, so the flat screen cannot flip off in between.

Live, New Game: camera cut, BLACK NOW, frozen, **"cutscene began, flat screen going on" in the same look**, 1.51 s of
black, fade back in with "James's head shown", then "the sequence plays on". The eye pictures from the black through
4 s after the fade-in all show the same first frame of the shot until it plays: **the cutscene now starts on its
first frame.** Not known: sound in step after the 1.5 s freeze (Tefa's ears).

## 3. Skipping by script works: a held Space `[verified-live 2026-12-19, n=1]`

Space held 3 s through PostMessage (key down, repeats every 50 ms with the repeat bit, key up; `cutwatch.py` in the
recon folder) skipped the opening 15 s after it started playing. The sequence ran through its six remaining camera
cuts in one tick, then stop (BLACK NOW), finished, the flat screen off, 1.58 s, back in, in play. The skip widget's own
`OnSkipedFadeOutAnim` did **not** fire on this skip; Stop did the work. Taps never skipped (note 2026-12-19i).

## 4. The wire piece (SH2-065): it is in the reflection, and it can be hidden from the eyes `[measured 2026-12-19, pretend headset, one spot]`

The town start (`town-start-big-map` swapped in, put back after, the save folder identical to the copy taken first).
The rough ground right in front of James: the piece (30 cm, 6 m ahead, 8 m up) left no trace in its reflection: that
ground hardly reflects. The bright puddle on the road (head yaw 215, pitch -22 on the simulator), the piece 20 m ahead
and 4 m up so its mirror image falls in it (file `30 20 4 20`):

| piece | in the puddle | in the sky |
| --- | --- | --- |
| none (twice) | nothing | - |
| 30 cm (twice, toggled) | a dark streak at the puddle's edge | a bar |
| 20 cm | thinner streak | thin bar |
| 10 cm | faint | thin line |
| 30 cm `hidden`, b119 (main pass off) | streak | **still a dark bar**: the depth pass drew it and the fog took it for solid |
| 30 cm, main AND depth pass off (by hand through the connector, then b121's own code) | **streak** | **nothing** |

5 cm was skipped: 10 cm is already near the limit. Sheet: `wire-piece-puddle-sheet.png`, `b121-hidden-piece-puddle.png`.
**So the stand-in road is open:** fat (30 cm or more) pieces the eyes never see, along each power line, show up in the
Lumen reflection. The game's real wires were in the same view and not in the puddle, which is Tefa's complaint. Not
known: the cost of the trace-distance change (`r.Lumen.TraceMeshSDFs.TraceDistance` 180 -> 3000 while a piece stands),
how it looks worn, and how the streak behaves as the head moves (n=1 spot, one head pose).

## 5. b121: `hidden` also takes the piece out of the depth pass

`wiretest.cpp`: `bRenderInDepthPass` (a bitfield bool, set through its own property mask) off, then
`SetRenderInMainPass(true/false)` to redo the render state. Checked live (table above, last row).

## 6. Left as found

Saves put back and checked against the start copy. Profile: still in test dress as before; no `sh2vr_wiretest.txt`.
b121 installed and recorded. Game, injector and simulator closed by the game's own quit.

## 7. Next

- Tefa's wear (/ms): two cutscenes' start and end, and a skip: flicker left? black too long? sound in step after the
  freeze? If the flicker stays: his choice of the three ways out (note 2026-12-19j section 4).
- SH2-065, /pd: the wire table: where the game's power lines run (their meshes or splines read from the level), and one
  hidden piece along each, made and removed with the level; the trace distance only while pieces stand.

## 8. b122: the last gameplay frame frozen, a world to look around in (SH2-081) `[compile-verified 2026-12-19; NOT run]`

Tefa after the session, word for word: *"can the last frame of gameplay be frozen when going in to a cutscene, instead of
the first frame of the cutscene, not sure if it is possible to have either when a button press takes me to a cutscene to
freeze the last frame right at the button press, and the last frame before a cutscene triggers when just walking in to
one"*; then *"6 yeah it has to be one i can look around in, otherwise a frozen still would cause motion sickness 7 ok"*
(7 = a switch beside b120's first-frame freeze). Built at the desk (the PC busy with another game).

- **`sh2vr_cutlastframe.txt`** in the profile turns it on (`2` in it = the world keeps moving). Without it b122 = b121.
- At the cutscene's first camera cut, in the hook (before that frame is drawn): the camera manager's last place and
  direction are read (the last gameplay frame's, `[inferred, UE 5.1]`: the camera cache is written at the end of the
  world's tick); James's camera part is cut loose (`SetAbsolute`, the vaults' way) and pinned there; the view is handed
  back to James. A hook AFTER the game's own camera-cut handler puts the view back on James if the handler gave it to
  the cutscene's camera again. One catch covers a button press and walking in: whatever leads in is still gameplay
  until the cut.
- Next tick: the sequence frozen (b120's pause), the world paused (`SetGamePaused`, no menu), the head free (the
  injector turns the view by the headset). 0.2 s clear, then a 0.6 s fade to black, frame by frame by
  `SetManualCameraFade` (the engine's own timed fade would not run in a paused world `[inferred]`).
- In black: the world on again, the camera part back on its arm (place first, tie second: b089's lesson), the view to
  the cutscene's camera, then b120's way: the switch, 1.5 s, the fade in on the cutscene's first frame, play.
- Guards: a stop or skip while frozen ends the freeze where it is and fades back; a freeze is ended after 3 s whatever
  happened; anything unreadable = b120's black at once.
- Not known `[hypothesis]`, the log says (`cutfreeze:` lines): whether the game's handler re-takes the view (the line
  "gave the view to ... back to James"); whether the cutscene moves James on the cut tick (the line gives his distance
  from the pinned spot); whether the camera part's pinned direction fights the headset's turn; sound (a paused world
  pauses the game's sounds for the 0.8 s); a cutscene starting in the middle of a vault (both parts move the camera).
- Freezing at the button press itself (earlier than the cut) is not built: it needs the game's interaction start found;
  the cut is the last gameplay frame either way.
