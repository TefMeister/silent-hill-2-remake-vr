# 2026-12-26b: the glass and light faults, read with NO game running: the clips measured, who holds the texture memory, a brightness hold built (not run)

/pd, Fable, the Build PC, 21:30 to 22:00. **The game was not launched (Village was running in another window) and
nothing written here has been run.** Tefa: "5 is what i need you to work out - please don't start the game ... just do all
the pd work on it if you can". Job: prompt AZ (the four glass and light faults worn on b199), its no-game half.

Tools and raw results: `dev-archive/recon/2026-12-26b-glass-and-light-no-game/` (`flicker.py`, `strxref.py`,
`pulse-clip.txt`, `shift-clip.txt`). The evening's hand-over file (`inbox/2026-12-26-mod-glass-switches-worn-live-...`)
is folded in here as section 6 and removed from the inbox.

Installed stays **b199**. Built and NOT installed: the source in `dev-archive/native/` as of this commit
(`steadylight.cpp`, the `devcvars.cpp` fallback); the next live session installs it as **b200** with
`build.sh --deploy`.

## 1. The cupboard glass "pulse" (SH2-159, F-701): it is frame-to-frame noise, on those panes only

Tefa's clip "sh2 pulsating flicker.mp4" (1.6 s, 94 frames at 60 a second, one eye), three areas, `flicker.py`:

| area | jump between two game frames, share of its mean |
| --- | --- |
| the small frosted panes, lower left cupboard | **28 %** |
| the wall beside them | 3.2 % (the head moves in the last third; steady to 0.1 % before it) |
| the large glass doors of the right-hand cupboard | 2.2 % |

`[measured 2026-12-26, n=1 clip]`

- The panes change brightness with EVERY new game frame (the recorder repeats 19 of 94 frames; each new one differs),
  between roughly three levels, the brightest more than twice the darkest. There is no period, so it is not something
  switched on a timer (ours or the game's): a timer would show as a rhythm. "Pulsating steadily" in the headset is this noise.
- The wall and the larger glass a hand's width away are steady. So it is NOT the exposure and NOT the room's light: it
  is what THOSE panes reflect. In the clip the white-hot window is at the left edge of the same view.
- `[hypothesis]` It is the glass's own mirror light, drawn with too few rays and no smoothing over time. Two facts
  already on file point there: (a) the engine's Lumen reflections function hands see-through surfaces ("front layer")
  their picture WITHOUT the time blend (`reflwipe.h`, read in the exe 2026-12-19: "the front-layer and water forms of
  the same function skip the time blend"); (b) our own speed rows in `tuning.cpp` trace a quarter of the rays
  (`r.Lumen.Reflections.DownsampleFactor` 2, game 1) and rebuild from 3 neighbours instead of 5
  (`...ScreenSpaceReconstruction.NumSamples` 3, game 5). A ray that hits the bright window in one frame and misses it
  in the next, with nothing averaging the frames, is exactly a pane that flips between a few levels.
- What speaks against "the game has not done it before" being about b199: by their build notes b196 to b199 do not
  touch the reflections (the load screen, the cutscene fades, the weapon in a move, the volume guard); their diffs were
  not re-read for this. `[hypothesis]`
  The two rows are from 2026-11-13. Tefa first stood in this kitchen with the game's values at 17:28 that evening.
- **The one test that decides it** (desk headset, the kitchen, a fresh start, `flicker.py` on a 5 s recording each):
  as it is; then `r.Lumen.Reflections.DownsampleFactor 1` alone; then `...NumSamples 5` alone; then both; then
  `r.Lumen.Reflections.MaxRoughnessToTrace 0.4` (the game's) on top. The pane's jump should fall towards the wall's
  2 to 3 %. If none moves it: the front layer's own switches next (`r.Lumen.TranslucencyReflections.FrontLayer.*`,
  list them with `strxref.py <exe> list TranslucencyReflections`). If the rows are the cause the cure is a choice:
  the game's values everywhere (costs the frame time the rows bought, measure it), or only near glass.

## 2. "Adaptive brightness" (SH2-160): the clip does NOT show the whole picture changing

Tefa's clip "sh2 shifting lighting fault.mp4" (16.4 s, the flower shop's front, head nearly still), `flicker.py`:

| area | lowest to highest over 16 s |
| --- | --- |
| the whole picture | 56.6 to 59.7 (and all of that rise is in the first half second) |
| the grass | 60.0 to 65.1 |
| the left glass door | 32.8 to 38.1 |
| the boarded window | 67.4 to 82.5 (the head drifts across its bright posters) |
| the fog, top right | **42.2 to 81.8** |

`[measured 2026-12-26, n=1 clip]`

- An exposure that adapts moves EVERYTHING together. Here the solid things hold; what swings is the fog (and what is
  seen through it). So in this clip the "shifting light" is the drifting fog's brightness, or the exposure did not
  move during these 16 s because the head was still (an adapting exposure answers to where one looks).
  **Tefa's own words stand ("adaptive brightness is clearly on ... all over the game"); this clip just does not hold
  the proof either way.** The first live run must read the numbers while it happens (section 3's log).
- Read in the exe (`strxref.py`): the game has the engine's stock adapting exposure, whole: `r.EyeAdaptationQuality`
  (its help text: "<=0: off (fastest) ... 2: normal quality (default)"), `r.EyeAdaptation.MethodOverride` (its help
  ends "3: Manual"), `r.EyeAdaptation.ExponentialTransitionDistance`, `...LensAttenuation`, and every
  `AutoExposure*` setting of the post-process volumes. `[inferred-static 2026-12-26]`
- Already on file (dossier 26): both eyes hold the same exposure in play, 0.00129 at the town start (the scene's light
  is in large units) `[measured 2026-12-05, n=1 place]`; `r.EyeAdaptation.PreExposureOverride` changes the whole
  picture: a dead end.
- **Not usable as the hold, by reading:** `r.EyeAdaptationQuality 0` (stock Unreal then pins the range to 1, which in
  this game's light units is far too bright `[hypothesis, from the stock engine; one look decides]`);
  `MethodOverride 3` (takes the camera's own lens numbers, not the level's).

## 3. The brightness hold, built behind a switch, OFF (`steadylight.cpp`, for b200) `[compile-verified 2026-12-26]`

- What it does: each post-process volume of a level sets the lowest and the highest brightness the picture may adapt
  to in its area. The hold sets both to ONE value between the volume's own two. The brightness then follows WHERE
  James stands (the volumes still blend at their borders as the level's makers laid them), no longer where he looks:
  "8 hold fully still" (Tefa). The volume's own numbers are kept and put back when the switch goes off.
- `sh2vr_steadylight.txt` in the profile, read every second, live both ways: `1` = log only; `2` or `2 0.5` = hold,
  the second number is where between lowest (0) and highest (1); no file = nothing.
- The log (`steadylight:` lines, written when anything changes): every volume around the camera with its priority,
  weight, blend radius, whether it sets the range, lowest, highest, method, speeds, bias; how many volumes are held
  (read back after the write); whether the numbers are exposure steps or light levels in this game.
- The halfway rule is tested with numbers (`tests/steadylight_test.cpp`, 24 checks; all 29 test programs pass).
- Cutscene volumes (`/Cinematics/` in the name) are left alone: their track writes them every frame.
- **Not established, the first run answers each:** whether the adapting comes from the volumes at all (a camera's own
  settings would not be touched); whether anything in play writes a volume's settings after load (ours then takes the
  new value as the game's own); which point looks like the game at rest (start at 0.5, compare indoors and outdoors);
  what a held exposure does at a doorway between a dark room and the street.
- **The diagnostic that shows the DERIVATION is wrong, not a knob:** mode 1 at the flower shop and in the kitchen: if
  the volumes there show "not set" or lowest = highest already, the volumes are not what adapts and this module is the
  wrong lever; read the exposure from the two eye records then (`recon/2026-12-05-right-eye/viewstate.py read`).

## 4. The texture memory limit (SH2-157, F-699): the GAME sets it, once, at the highest rank

Read in the exe `[inferred-static 2026-12-26]`:

- `exe + 0x120245B`: the game looks `r.Streaming.PoolSize` up, asks a routine for a number (`exe + 0x12116B0`; the
  thresholds say megabytes of card memory) and picks: 11776 or more -> **4096**; 7680 or more -> 3072; 5632 or more ->
  2560; else 2048 (and 2048 when a second check at `exe + 0x12061F0` says so). It runs ONCE (a guard byte).
- It sets the value through `exe + 0xB73DD0` (the engine's "set a whole number") with the flags `0x0A000000`: the
  engine's highest setter rank, "set by console".
- That is why this PC's 16 GB card sits at 4096 whatever the settings menu says, and why the value is the same on
  every start.
- **Why our plain set was refused (log 17:14:37: "r.Streaming.PoolSize 4096 -> 4096") is NOT proven.** By the stock
  engine a lower rank loses to a higher one; but the injector's plain set is thought to carry a rank above all, and its
  source is not on this PC. `[hypothesis]`
- Built for b200 (`devcvars.cpp`), measured rather than assumed: when a value in `sh2vr_devcvars.txt` does not take, it
  is asked again with the console's rank, then as a typed console line, and the log line says which took or that all
  three were refused. `[compile-verified 2026-12-26]`
- If all three are refused: patch the game's own pick instead (the four constants at `exe + 0x1202478..0x12024A2`), or
  set it before the game's one run.
- Then Tefa wears 6144 on the road to town (about 5 GB of card memory was free there).

## 5. Two things on file that the evening's tests ran into

- **`r.SSR.Quality 0` (SH2-156) was already measured as harmful, 2026-12-22** (note 2026-12-22b, section 2): "makes one
  eye's pane far darker than the other (27 of 255): never set it" `[verified-live 2026-12-22, n=1, the flower shop]`.
  Tonight it was set live and the hand shape in car glass went. Both can be true (one eye's pane going dark would also
  remove the hand). And **SH2-161 (things through glass white and see-through) was pictured with SSR at 0**: it may be
  that setting and nothing else. First live look: SH2-161's spot with the game's own value, from a fresh start. SSR 0
  is not a candidate for the build until both eyes are measured with it (`glass.py`).
- **The flower shop's eye difference (SH2-091):** the 12-22 measurement (`glass.py`: 3.0-3.4 -> 1.1 with the read off)
  was of a broad dark beam over the posters. Tefa, wearing it with the read off: "flower shop still has eye
  difference". So what he sees is not that beam, or not only it. Open: what he sees (his screenshots of 16:57 to 17:56
  were not gone through in this session); the one unretraced step of the first run (SSR back to 3, then a save load).

## 6. The evening's live record (from the inbox file, Tefa's words kept)

One game process, started 16:55, b199, the real headset:

| time | switch | Tefa's words |
| --- | --- | --- |
| 17:01 | `sh2vr_glassfix.txt` in (`r.Lumen.TranslucencyReflections.RadianceCache` 1 -> 0) | at the car: the hand shape in the window "still on"; later "7 keep" for the lighter pane |
| 17:08 | `r.SSR.Quality` 3 -> 0 | "the hand shadow was gone though" `[reported, n=1 car]` |
| 17:09 to 17:14 | fog cells 10 + depth 64, then back to 8 / 96 | "back for the fog" |
| 17:14 | `r.Streaming.PoolSize` 6144: refused, stays 4096 | |
| 17:27 | indoors (a kitchen, a tape recorder) | "glass on the cupboard doors is off, looks white basically, and this recorder screen was not illuminated like that before" |
| 17:28 | glass fix file out | "glass is flickering now" |
| 17:31 | SSR back to 3 | "still flickering, the glass before this step looked better, just the light reflection on it is flickering" |
| 17:33 | SSR 0; `r.Lumen.RadianceCache.ForceFullUpdate` 1 for 3 s | "still on, it's like pulsating steadily" |
| after | a save load | "still here. game has not done it before" |
| 17:36 | SSR 3: every value as at the game's start | "it is still pulsing. one thing though, whatever you did, made the double/eye difference at the flower shop go away" |
| 17:41 | a FULL RESTART | "eye difference is back, window still pulsating"; "kitchen one is pulsating" |
| after | fresh run, glass fix ON in play (read back 0), flower shop | "flower shop still has eye difference" |
| after | one step per look: the read 0 -> 1; SSR 0; ForceFullUpdate 3 s | each: "still here" |

- `[reported, n=1]` The glass fix (the read off) makes INDOOR glass white: not usable as it is (F-700). The "keep" is
  withdrawn.
- `[disproved 2026-12-26]` "The off/on leaves one shared store, so it pulses": the pulse survived a full restart.
- Decided by Tefa: brightness "8 hold fully still"; the fog pair "back for the fog", not offered again; "9 please save
  this job for now". Rule from the evening: neither glass switch is flipped during his play again.
- The dev settings file is byte for byte its 17:09 backup; `sh2vr_glassfix.txt` is out.

## 7. Small things found on the way

- `sh2vr_placelog.txt` has been in this PC's profile since 2026-12-18: the mod asks every post-process volume for its
  bounds once a second in every session since. Harmless to the picture; it is a measuring switch left on (its lines
  were useful tonight). Left in place; say so before a performance measurement.
- `deployed.sh check` said CHANGED: the stamp was older than b199's install. The build register names b199; the stamp
  was renewed.
- The engine-research inbox file about closing the game by its own window (from Village) is on the board as a row.

## 8. Not established

- Everything in sections 1 to 5 that is not tagged `[measured]` is a reading; none of it has run.
- The pulse on the real headset's own frames (the clip is a 60-a-second recording of one eye).
- Whether the kitchen pulses on a build before b199, or on the flat screen.
