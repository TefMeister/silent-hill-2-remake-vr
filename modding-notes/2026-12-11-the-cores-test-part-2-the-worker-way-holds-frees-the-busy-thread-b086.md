# 2026-12-11: the cores test, part 2: the worker way holds, frees a quarter of the busy thread, gives about 0.45 ms (b086)

/lm, Fable, prompt C (row SH2-049), the pretend headset, the named save `prison-armory-all-weapons`, 2026-12-10 23:12
to 2026-12-11 00:1x. Tefa was at the PC doing other things and saw the game window now and then. Tools of the run:
`dev-archive/recon/2026-12-10i-cores-test-2/`. Closed by the window's own close both times; saves put back, 14 files
the same by hash; `sh2vr_cmdcount.txt`, `sh2vr_lessdraw.txt` and `sh2vr_rdgworkers.txt` removed from the profile.

**In one line:** the three bytes at exe+0x3FEA038 (`45 33 c0` -> `44 8b c0`) make the render graph hand its pass
lists to worker threads. It does not crash, the picture is the same, the RHI thread's own work drops from 13.4 to
10.0 ms a frame, and the frame gets 0.25 to 0.67 ms shorter where it was over the simulator's 90 Hz cap. Another
thread is the limit after that. b086 carries it as a switch file, OFF by default. Not worn.

## 1. What was measured

| what | the game's own (inline) | the worker way | how sure |
| --- | --- | --- | --- |
| crash within 30 s of the change | - | none | `[verified-live 2026-12-10, n=1]` |
| held 10.5 min at the armory, then a 16 s walk in the room | - | game up, no crash | `[verified-live 2026-12-10, n=1]`; NOT a walk outside |
| the RHI thread's samples inside the inline replay (0x3f9e0db) | 53.4 % (note 2026-12-10h) | 7.3 % (6,928 samples, 20 s) | `[measured, n=1 each]` |
| draws a frame on the presenting thread, of all draws (level 2) | 2,356 of 4,901; 4,000 of 4,914 on b086 | 51 of 4,895; 49 of 4,916 | `[measured, n=2]` |
| command lists submitted a frame (level 2) | 123 in 50 submits | 178 in 75 submits | `[measured, n=1]` |
| RHI thread, ms of work a frame (threads2.ps1, level 0, not paused) | 13.41 of a 13.77 ms frame (97 % busy) | 10.01 of a 13.35 ms frame (75 %) | `[measured, n=1]` |
| next busiest thread (id 13452), the same reading | 9.62 ms | 9.95 ms | `[measured, n=1]` |
| the frame, level 0 (the fuller drawing, about 14 ms), A/B/A | 14.13 to 14.40 | saves +0.67, +0.45, +0.25 ms | `[measured, n=3 rounds]` |
| the frame, level 2 (the build's own), A/B/A before any pause | 11.83 to 11.97 (close to the 11.1 cap) | saves +0.00, +0.17 ms | `[measured, n=2 rounds]`: too near the cap to show |
| inner size 58 % against 40 % | 14.03 / 14.03, then 14.00 / 13.70 | 13.40 / 13.07 | `[measured, n=1 or 2]`: the card is not clearly the limit either way |
| picture, simulator pictures 2 s apart | noise: mean 0.35, max 25 | against inline: mean 0.29, max 46 (inside the noise) | `[measured, n=2 pairs]` |
| loud green / purple pixels in the flat window, 10 pictures a second | 0 in 45 s + 45 s | 0 in 45 s, 0 in 10.5 min, 0 in the walk, 0 over 14 flips | `[measured]` |

Base readings before anything was changed, level 2: 11.67, 11.63, 11.67 ms (the PC was quiet: nothing over 8 % of
one core). Later the same build read 12.9 to 13.1 ms: tonight's times are comparisons inside one A/B/A, never a base.

**Reading it:** the RHI thread stops being the limit (97 % -> 75 % busy) and the frame only gains 0.4 ms, so with the
worker way something else holds the frame at about 13.3 ms at the fuller level. No single thread was at 100 % in that
reading and the smaller inner size gave 0.3 ms: which thread or wait it is, is NOT established. The worker threads'
load roughly doubled (1.9 -> 3.3 ms each on the busiest two).

## 2. Three things that spoiled readings, and what was done about each

1. **The game was paused for 5.5 minutes and nobody noticed (23:25:36 to 23:31:08; Tefa: "it was paused").** The
   "controller disconnected" box came up, and the timing tool's Enter at the box left the pause menu up. Paused, the
   game sits at the simulator's cap (11.1 ms) whatever is switched; every number taken in that window was thrown away
   (the first per-thread split, three A/B/A rounds, the "it is on the cap" readings). Tefa: "again State-o-matic is
   for this sort of things exactly!". Done the same session:
   - b086 writes `paused yes/no` on its 5-second `alive:` line (GameplayStatics.IsGamePaused).
   - State-o-matiC gives the verdict **paused** from a game's own log line (`paused` / `resumed` patterns in
     `routes/<game>/player.json`; Lanes test copy, committed locally, not released). Proven on the running game:
     paused by hand -> "paused"; unpaused -> the sign false `[verified-live 2026-12-11, n=1]`.
   - `ab.py`, `wincap.py`, `soak.py` here throw a reading away and take it again when the box, a pause or a menu
     change falls inside it. `measure.py`'s own `clear_box` still presses Enter: board row.
2. **Green speckles and purple flashes in the flat window (Tefa, three reports and a picture).** They come from
   changing `r.ScreenPercentage` 58 -> 40 with the game's OWN way of drawing: 3,391 / 2,741 / 10,092 loud green pixels
   at 5.3, 15.3 and 25.3 s of a run that flipped the size every 5 s, gone within 0.6 s `[measured, n=4 flips]`. None
   with the worker way held or flipped. The simulator's eye pictures of its own flash incidents hold none (8
   incidents, 22 frames each, 0 loud pixels): the speckles were only ever seen in the flat window. A test's side
   effect; the size does not change in play.
3. **The start crash came twice in a row** (23:15 and 23:18, both about 50 s after the pawn, access violation reading
   0xa0 at exe+0x2ae8984, UEVR's stereo hook logging the same address just before; `sh2vr.dll` not in the stack). The
   same place as 2026-10-31 and 2026-11-12. In both runs the load screen never reported gone and Enter was pressed
   for 50 s; the third start (Enter stopped after 40 s at most) and the fourth were clean `[measured, n=2 + 2]`:
   whether the long Enter pressing has a part in it is `[hypothesis]`.

The "controller disconnected" box came up 8 times in the first 5 minutes of the soak (every check, then never
again), and at least 4 more times in the evening. It pauses the game each time. Known on the pretend headset since
October; with or without the worker way. A cure at the source is a board row (the widget is
`/Script/GameBase.LostPadWidget`, an AskDialogWidget: AcceptKeys Enter / pad A / right mouse).

## 3. b086

`rdgworkers.cpp` / `.h`: switch file `sh2vr_rdgworkers.txt` in the profile (1 = the worker way; 0 or no file = the
game's own, put back), looked for every 2 s. The two bytes are written in one 16-bit store and only when the 31 bytes
around them are the ones found (another game version: a log line, nothing touched). Proven live: file 1 -> draws on
the presenting thread 4,000 -> 49; file 0 -> 4,005; file 1 then removed -> 4,001; four log lines
`[verified-live 2026-12-11, n=2 each way]`. **The step that runs last:** the render thread reads the bytes at the end
of every graph, so the change holds from the next frame; nothing of ours runs after it. Build history: `Frame
rate/v0.1.0-b086`. Installed, the switch file absent: b086 draws exactly as b085.

## 4. NOT established

- Worn: nothing. On the real headset (72 Hz, 13.9 ms) the RHI thread was the limit in heavy places; whether the
  0.4 ms here becomes more there (or nothing) is the test that matters.
- Outside: the walk was inside the armory. The town (more draws, fog) was not run with it.
- What holds the frame once the RHI thread is free.
- Rare faults: 10.5 minutes without a flash or a crash is not "safe". Epic left this off in 5.1 for a reason nobody
  wrote down here `[reported, from memory]`.
- The narrower version (only big lists, only the decal passes: prompt step 3) was not needed and not built.

## 5. Left, in order

1. Tefa wears it: `sh2vr_rdgworkers.txt` 1 against no file, at the armory and on a street, threads2.ps1 beside it.
2. The pretend headset at the town start with it held, 10 minutes and a real walk (health watch on).
3. What holds the frame after the RHI thread: waitstacks.py on the game and render threads with the worker way on.
4. The pad box: the mod dismisses it by itself in VR (a controller box makes no sense there) or a tool-side clear
   without Enter. `measure.py`'s `clear_box` meanwhile: check paused after its Enter.

## 6. The same night, later: Tefa wore b086, then the town on the pretend headset (b087)

**Worn (Tefa, Quest 3, Virtual Desktop; he loaded his own save; three starts, all clean):**
- "draw distance needs to be higher": every draw-distance setting read at the game's own value (`r.ViewDistanceScale`
  1, quality 3). Set to 2 live: "draw distance better thanks". Now in this PC's `sh2vr_devcvars.txt` (row SH2-064).
- The worker way ON from the start of the third run: "it felt smoother! but maybe it's just wishful thinking and i
  did play with ultra and SSW on just to try it, and i don't like these warp things at all"; "no flickers"
  `[reported, Tefa, n=1]`. That run's frame times (median 27.8 ms) are Virtual Desktop Ultra with SSW: no base.
- "the shadows and images in the puddles, when i run, they do pop in front of me, sometimes when i walk too, like
  things load in too late."
- "i tried it on medium too, and that works great, just needs that little more push to be a consistent 72fps."

**The town start, pretend headset, b086 `[measured 2026-12-11, n=3 rounds / n=1 where said]`:**
- **The worker way LOSES outdoors:** inline 12.20 / 12.03 / 11.80 / 11.90 against worker 12.57 / 12.53 / 12.53:
  -0.45, -0.62, -0.68 ms. The busiest thread there (96 % busy, 11.47 ms a frame) drops to 86 % (10.83 ms) and the
  frame still gets longer (83.9 -> 79.5 a second in threads2's own count); the two busiest workers go 4.0 -> 4.9 ms.
  So the armory's +0.45 ms and the town's -0.6 ms: it depends on the place, and it is NOT a default. Why it loses
  there is not established (more lists to close and submit, or the workers taking cores the other threads need:
  `[hypothesis]`).
- Held 10.3 min in the town: no crash, no flashes. The "walks" did not happen (James moved 22 cm: the pad box or a
  pause came 17 times in those 10 minutes, about once per stick command) `[measured]`. A walk outdoors with the
  worker way is still NOT done.
- What the pop-in candidates cost, standing at the town start, A/B/A, n=1 each: small things' shadows at the game's
  own distance (`r.Shadow.RadiusThreshold` 0.04 against our 0.1) 0.07 ms; `r.Shadow.DistanceScale` 1 against the
  game's 0.85: 0.00; `r.LumenScene.SurfaceCache.CardCapturesPerFrame` 300 against the game's 150: 0.02 (standing
  still: it fills the reflected scene while MOVING, so the moving cost is not in this number); `r.ViewDistanceScale` 2
  against 1: 0.28 ms.

**Done about the pop-in, all unworn:** b087 moves `r.Shadow.RadiusThreshold` out of the build's default level (it is
level 3 of `sh2vr_lessdraw.txt` now); `sh2vr_devcvars.txt` on this PC sets `r.Shadow.DistanceScale 1` and
`r.LumenScene.SurfaceCache.CardCapturesPerFrame 300` (a # in front undoes each). Why these: shadows that start only
near James were our own saving; the puddles show the reflected scene alone since the eyes' own picture was taken out
of them (2026-12-05), so a slowly filled scene shows as things arriving late `[hypothesis]`. Whether the pop-in is
gone is Tefa's to say.

**Left for "that little more push" without changing the look:** nothing found tonight that pays everywhere. The
worker way pays indoors only. Open: what holds the frame with the RHI thread free (waitstacks.py, not run), the pad
box (SH2-062), a newer UEVR (SH2-061).
