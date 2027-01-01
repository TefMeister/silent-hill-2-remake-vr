# 2027-01-01i: the card's frame step by step on the REAL headset (car park, town start), and the town without its fog box

Build PC, a short /lm from 15:08 to 15:50, the real headset on the desk (Virtual Desktop), nobody wearing it. **b264 installed, nothing built,
nothing changed in the mod.** `[ID SH2-163]` `[ID SH2-240]`. All numbers `[measured 2027-01-01, real headset, n=1 start each]`.

## 1. b264 starts on the real headset

Two fresh starts (`very-beginning-car-park`, `town-start-big-map`), both IN PLAY, "headset on", no crash in either log, both closed by the
game's own quit, the saves put back (14 files the same by hash each time). b254 to b264 had only been started on the pretend headset until now.
This says it starts and stands; it says nothing about hands, guns or Enhanced VR Presence (nobody held anything).

## 2. The same tables as note 2026-12-27 sections 4 and 8, now on the real headset (`steps.sh <save>`, no `sim`)

Each eye is 1416 x 1544 here. Folders: `dev-archive/recon/2026-12-26c-breakdown/steps-very-beginning-car-park/` and `steps-town-start-big-map/`
(each with `RUN.txt` = what the run printed and `NAMED.txt` = `name_steps.py`).

| place | card, timed (real) | the same on the pretend headset (2026-12-27) | bounce light off | fog off | see-through grid off | all shadows off | reflections off | inner size 58 to 50 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| lookout car park | 16.0 ms | 11.6 | -6.2 (16.06 to 9.87) | -0.6 | -0.6 | -1.3 | 0 | -0.95 |
| town start (the big map) | 15.5 to 16.1 | 10.7 | -5.7 (15.66 to 9.95) | **-2.5 (16.18 to 13.70)** | -0.7 | 0 (+0.4, noise) | -0.2 | not read off here, see RUN.txt |

- The real headset's frame is about 4.5 to 5 ms heavier than the pretend one's at both places; the ORDER of the parts is the same
  (bounce light first by far, then the fog in town, shadows only at the car park, reflections nothing).
- Steps no switch touched ("not named"): 7.1 ms at the car park, 6.2 ms at the town start (pretend headset: 7.0 and 5.9). The floor does not
  grow with the real headset; what grows is the bounce light and the size-bound steps.
- The engine's own counter agreed with our timer: 15.9 ms at both places before the timer came on, 16.1 to 16.2 with it (the timing costs 0.3 ms).
- LEFT on SH2-163's real-headset row: only the naming of the "not named" steps (the upscaler, the mirror copy, the world's shapes).

## 3. The town start with the fog box off (`r.VolumetricFog 0`), SH2-240

Tefa, watching the monitor during the table: would a further, thinner fog save frames; then: show me the cheaper, simpler fog; then: would the
game work with no fog and only the pop-in fixed. Word for word: `mod-ideas/inbox/2027-01-01h-sh2-simpler-cheaper-fog-shaped-by-us.md`.

Pictures (the finished left eye, `outshot.py`; `D:/SH2 builds/sh2-170-pictures/`): `sh2-240-town-fog-as-is.png`, `sh2-240-town-fog-simple.png`,
`sh2-240-town-haze-a.png`.

- **With the fog box off the whole street is there**: the flower shop, the trees, the building across the road, a van, a clouded sky. Nothing
  missing or half-built at this spot, James standing still. `[measured, n=1 spot]`
- **And the frame is 2.5 ms cheaper with all of it visible.** So the town behind the fog is drawn today as well; the fog box hides it, it does
  not spare it. (My first answer to Tefa, "further away means more town to draw", is `[disproved]` for this spot.)
- **The game's plain haze (ExponentialHeightFogComponent of `AtmospheresCtrl_C_1`) is all but invisible by itself**: FogDensity 0.015, second
  fog 0.02, height falloff 0.2, VolumetricFogDistance 7000, VolumetricFogExtinctionScale 2.3176. All of today's look comes from the fog box.
- **The game writes the haze's values back at once**: `SetFogDensity 0.25` and `SetFogHeightFalloff 0.02` through the connector returned, and the
  next read gave 0.015 again; the picture after them is the same as without. `[measured, n=1]` Something (the atmosphere controller, most likely:
  the component also rides at the camera's own place) sets them every frame. Shaping the haze therefore needs OUR plugin to hold the values
  after the controller's turn each frame, or the controller's own inputs changed. Not built.
- NOT tested: walking (pop-in), other streets, indoors, cutscenes, places whose far side is a cheap stand-in; what the fog box does for the
  torch's beam and the light shafts (they go with it).

## 4. A passing picture: the puddles with reflections off

Tefa's screenshot of 15:26:42 was the "reflections off" row of the table (`r.Lumen.Reflections.Allow 0`): flat grey puddles. It saves 0.2 ms
here, so there is no speed reason for it. His words: "i kinda like that look, but it might make the game look broken". No decision, no row.

## 5. Tefa's word, and a second short run (15:45 to 15:49, real headset, the town start)

Tefa, 2027-01-01: "once the EVP session allows it, please do the far away haze". So SH2-240 is the light haze of our own in the distance.

The controller's own override does not reach the fog as called `[measured, n=2]`: `OverrideGlobalSettins(Data, DoOverride=true,
DisableSubVolumesDuringOverride=false, then true)` on `AtmospheresCtrl_C_1` through the connector, with `Data.ExponentialFogSettings`
FogDensity 1.0 and FogHeightFalloff 0.02 (everything else left at zero): the controller's `OverrideData` field then reads 1.0 and 0.02, so the
call and its numbers arrived, but the fog component kept 0.015 / 0.2 / 2.3176 for 8 s and 6 s. Switched off again with DoOverride=false.
(Picture with the override on: `sh2-240-town-override-zero.png`.)
The controller's fields that matter (150 fields read): `ExpHeightFog`, `OverrideData` (AtmosphericFogSettings, DirectionalLightSettings,
ExponentialFogSettings with FogDensity, FogHeightFalloff, FogDistanceScale, FogIntensityMultiplier, FogMaxOpacity, SecondFogDensity ...,
SkyBoxSettings, SkyLightSettings, Wind), `CachedAtmospheresDatatable` (the DataTable `SilentHillAtmospherePresets`),
`CachedPresetsOverridesDatatable` (`SilentHillPostprocessOverrides`), the moods `Location_CityFW`, `_CityNight`, `_CityOW`, `_HeavensNight`,
`_InteriorFW`, `_InteriorOW`, `_RoadToSilentHill`, `Default`.
Two ways left, neither run yet: (a) change the mood table's own rows in memory (the controller then sets our numbers itself); (b) hide the
game's fog component and stand a fog of our own in the world (the renderer uses the first one it has).

## 6. THE SOURCE IS FOUND AND THE HAZE WORKS (third run, 15:57 on, real headset, the town start) `[measured 2027-01-01, n=1 spot]`

- The mood table (`SilentHillAtmospherePresets`) holds ONE row, the neutral one (density 0.0216, fog-box thickness 0.288): not the town's.
- **The town's numbers sit in the level's weather volumes**: class `AtmosphereCtrlVolume` (actors named `SHPostprocessVolume_N` in the
  `..._Light` levels), each with a whole `SHPostprocessExpFog` block at +6268 (asked from the game, not fixed): Visible +0, FogDensity +4,
  FogHeightFalloff +24, FogMaxOpacity +28, StartDistance +32, FogCutoffDistance +36, SecondFogDensity +40, bEnableVolumetricFog +76,
  VolumetricFogExtinctionScale +104, VolumetricFogDistance +108, FogDistanceScale +168, FogIntensityMultiplier +184 (full list: the
  connector's `explorer/type` of `/Script/PostProcessVolumeEx.SHPostprocessExpFog`). 11 volumes were loaded at the town start (7 of
  EastCity, 4 of the road to town); three EastCity ones carry the town's 0.015 / 0.2 / 2.3176 / 7000.
- **A number written into the volume reaches the fog component within 3 s and stays** (FogDensity 0.3 written, 0.3 read on the component;
  `bEnableVolumetricFog` 0 written, the component reads false). This is the lever: the controller's own input, so nothing fights it.
  Also there: `PostProcessChildVolume` (6 loaded) with `SHPostprocessExpFogOverride` blocks and per-part override bits: not touched yet.
- New tool `dev-archive/tools/sim/haze.py` (show / set k=v ... / back; outdoor volumes = fog-box thickness over 0.9 when first seen).
- Pictures (`D:/SH2 builds/sh2-170-pictures/`), all with the fog box OFF, falloff 0.02, second fog 0:
  `sh2-240-haze-b-density03` (a faint haze, everything readable), `-c-density10` (the far side of the street greys out),
  `-d-density30-start8m` (buildings are silhouettes, the sky still clear above them), **`-e-density30-start8m-sky` (the same with
  FogCutoffDistance 0, so the sky is hazed too: reads as the town's own fog, smooth instead of rolling)**.
- Frame time, the engine's own card counter, there and back: haze d 15.7 ms, the game's own fog 17.7, haze d again 15.4: **about 2.1 ms saved**.
- NOT looked at: walking and pop-in, the torch's beam and light shafts (they were drawn by the fog box), indoors (left alone: only outdoor
  volumes are changed), other towns' volumes, cutscenes, the child volumes, what the otherworld's volumes hold.
- For the build: the plugin writes our numbers into every outdoor `AtmosphereCtrlVolume` as its level comes in (and puts the game's own back
  on the off switch), numbers from a file in the profile so Tefa's pick is a text change.

## 7. Tefa picks B "but only if you can make it foggy", and picture I (the same run)

Tefa on the five pictures: "b, but only if you can make it foggy somehow, otherwise i wanna try the no haze at all option" (whole quote:
mod-ideas inbox `2027-01-01h`; the rain he names there is `SH2-241`).
Tried with the plain haze's own numbers, no new cost (`haze.py`, keys added: sfalloff, soffset, camrel, origin, darken ...):
- F, G (`sh2-240-haze-f...`, `-g...`): a second, thick layer while the fog's height still rides with the camera (`camrel 1`): a white wall at
  arm's length. Useless.
- **H, I: the fog's height pinned to the ground** (`camrel 0`, `origin 107` = James's feet here), faint haze everywhere (density 0.3,
  falloff 0.02, start 0, cutoff 0 so the sky is hazed) plus a second layer that thins quickly with height:
  H second 1.5 / sfalloff 1.0 (thick, the shop is a shadow), **I second 0.6 / sfalloff 3.0: the street and the signs stay readable as in
  B, the air and the sky are grey, the far end closes** (`sh2-240-haze-i-ground-layer-thin.png`).
- What the plain haze cannot do by numbers: drift, clumps, wisps. It is smooth by nature. That would need soft fog sheets of our own
  drifting round the player (a build, cost not measured).
- `origin` is a world height: a fixed number is only right on this street. The build has to follow James's feet (or keep `camrel 1` and
  do without the ground layer).

## 8. TEFA'S VERDICT IN THE HEADSET: THE GAME'S OWN FOG STAYS (SH2-240 closed)

He looked at picture I live ("no that looks really bad unfortunately"), at no fog at all, at I again, and decided: "this is not gonna work
i'm afraid, and the original fog needs to be on"; "yeah that's how it has to be". `[reported, Tefa, real headset, 2027-01-01]`
So the 2.5 ms of the fog box is not to be had by replacing or dropping it. What stays of the afternoon: the tables of section 2, the
fog's real source (section 6) and `tools/sim/haze.py`, useful for any later work on the fog the game draws.
All numbers put back in the running game (`haze.py back` put 35 back; three it missed, added to the tool after its first look of that
run, were put back by hand: sfalloff 0.2, camrel 1, origin 0). Read back: every one of the 11 volumes as first seen, the fog component
0.015 / 0.2 / 2.3176, the fog box on; picture `sh2-240-game-fog-back.png`. A tool lesson: keys added to haze.py in the middle of a game
run are not in that run's first-seen file.

## 9. A CLUE FOR SH2-082, SEEN BY TEFA AND FOUND ON THE RECORDING: the mark a vanished sleeve leaves

Tefa, 2027-01-01, right after the run (b264, real headset, worn; the game's own fog on): "right now James hand that was visible in the
headset picture dissapeared, maybe i woke the controller up by accident, but the clue, that left the same eye difference slowly fading
mark on the screen in the shape of his hand, slightly brighter than the picture behind it and then slowly it blended into the rest of
the picture over a few seconds". `[reported, Tefa]`

On the run's recording of the headset view (one eye, 60 a second; kept, with the cut-outs, in `D:/SH2 builds/sh2-082-hand-mark-clue/`),
gone through frame by frame over the moment `[measured, n=1 event]`:
- At 2092.30 s of the recording James's sleeve (the green shape at the lower right, still for the minutes before) is there in one frame
  and gone in the next: it vanishes in ONE frame (`vanish-every-frame-crop.png`, frame 19 of the sheet).
- In that very frame the ground where it stood is BRIGHTER than the ground round it and GRAINY, in exactly the sleeve's outline.
- Over the next 10 to 15 frames the grain smooths; the brighter patch keeps the sleeve's outline and fades over seconds
  (`fade-3fps-crop.png`: clear for 1 s, weaker through 3 to 4 s, hard to tell from the ground after that).
What that says `[inferred-static from the picture, not proven]`: the ground behind the sleeve had no earlier frames of lighting to lean
on, so it starts from a raw, unsmoothed and brighter value (no close-range shading yet) and is blended in slowly. It is the same
"pops up brighter, then fades slowly" as SH2-082, here with a known cause of the pop: something that covered the ground went away at
once. So the fade is the bounce light's blend over time catching up on freshly uncovered ground, and the far-light refresh
(disproved as the cause on 2027-01-01, note `2027-01-01` section 5) is not needed to explain it. Whether the two eyes differ at that
moment cannot be read from a one-eye recording; Tefa says it was the same eye difference.
Next, cheap and with no build: the same event made on purpose on the pretend headset (hide and show the arms, `tools/sim/eyepop.py`
on both eyes), then with `r.Lumen.ScreenProbeGather.Temporal.MaxFramesAccumulated` lower and with the close-range shading step off:
which of the two shortens or removes the mark.

## 10. THE UNCOVER GLOW: NAMED, MADE ON PURPOSE, AND ITS CAUSE FOUND (16:52 to 17:20; `tools/sim/uncover.py`)

The name (Tefa asked for one, and took it: "uncover glow, i like the name!"): **the uncover glow** = something that covered part of the
picture goes away at once and what it covered comes up brighter, then fades over seconds. His second case of it the same day: "the
straight lines left by the edge of the the headset when i move my head quickly".

The test: the mod's own arms (its one PoseableMeshComponent) hidden in one frame with `SetHiddenInGame`, both eyes photographed
(the mod's own eye picture) about 2.5 times a second; in the tiles the arms had covered (48 x 32 grid), how much brighter than the
settled picture 6 s later. The town start, b264, the game's own fog. `[measured 2027-01-01, n=1 run each unless said]`

| headset | what was changed (held for the run) | glow 0.6 s after the hide, left / right eye, of 255 | under half by |
| --- | --- | --- | --- |
| pretend | nothing; James himself hidden (774 tiles) | +0.04 / -0.20: NONE | - |
| **real** | nothing | **+1.94 / +2.27**, then +2.30 / +2.07, then +2.09 / +2.17 (n=3) | 1.5 to 1.6 s (quarter by 2.1 to 2.6 s) |
| real | bounce light's memory 64 -> 3, NOT held (the mod's table put 64 back within seconds) | +2.66 / +2.96 | 2.0 s (void as a test of 3) |
| real | the bounce light's blend over time off (`...Temporal 0`) | -0.2 / -0.5: NONE | - |
| real | the close-range shading step off (`...ScreenSpaceBentNormal 0`) | +0.1 / -0.2: NONE | - |
| real | memory **10** (the game's own), held | -0.2 / -0.0: NONE | - |
| real | memory 24, held | +1.73 / +1.57 | 1.6 s |
| real | 64 with the quick mode (fraction 0.02, amount 1) | +2.76 / +2.44 (at 0.4 s) | 2.0 s: no help |
| real | 64, the reuse rule stricter (`...Temporal.DistanceThreshold` 0.0015 -> 0.0005) | -0.7 / -0.5: NONE | - |

What it says:
- **The glow is about 2 of 255 on this ground, the same in both eyes here, half gone after 1.6 s, gone after about 3 s**: what Tefa saw.
- **It is the price of our own shimmer cure.** `tuning.cpp` sets `r.Lumen.ScreenProbeGather.Temporal.MaxFramesAccumulated` to 64 since
  b219 (game: 10; SH2-082's shimmer: patches wandering by more than 1 % fell from 5.2 % of the picture to 0.8 %). With the game's 10 the
  glow is not there 0.4 s after the hide. tuning.cpp's own comment on b220 already names the price ("wall that has just come into view
  starts with a wrong, too bright first light, and the long memory held on to it"); b220's stricter reuse rule (0.0015) cured that for
  walls after a door, not for ground uncovered by something near that vanishes.
- **What is too bright at first is the close-range shading**: the settled ground reads about 2 of 255 darker with that step on than
  with it off (59.4 against 61.6), which is the size of the glow, and with the step off there is no glow. So freshly uncovered ground
  starts without its close-range shading and the 64-frame memory lets it in slowly.
- Three settings each remove it, each with a known or likely price: memory 10 (the shimmer back, 5.2 %), the reuse rule at 0.0005
  (at 0.001 the shimmer was back at 3.6 %, note 2026-12-30 section 15; 0.0005 not measured for shimmer), the close-range shading off
  (no shimmer price known; the ground near things about 2 of 255 lighter, 0.2 ms saved; SH2-045's note says the step changes the
  picture by 0.1 to 0.2 of 255 in play, measured elsewhere).
- **The pretend headset does not show it at all** (first reading 0.6 s after the hide; it draws two to three times as many pictures a
  second, so 64 pictures pass much sooner). This fault is for the real headset only.
- Tool trouble on the way, put right: uncover.py's first version could not read a setting's old value and so did not put it back
  (`...Temporal` and `...ScreenSpaceBentNormal` stood at 0 for two minutes; put back by hand, read back 1 and 1); it now refuses to set
  what it cannot read, and holds its settings against the mod's table for the run. All four settings read the mod's own values before
  the game was closed.
Not done: the shimmer measured with each cure (shimrun.py of 2026-12-30), the edge line after a quick head turn, a place indoors.

## 11. THE SHIMMER WITH EACH CURE OF THE UNCOVER GLOW (17:33 to 17:50, real headset on the desk, `room-after-garage`, b264)

Tefa: "yes measure the shimmer with both cures now". The two tools of 2026-12-30, each set held by the tools themselves, 2 rounds.
`[measured 2027-01-01, n=2 rounds each]`

`shimplace.py <out> 2` (SETTLE=8): patches whose light wanders by more than 1 %, and jumps per 1000 patches a second.
The camera did NOT stand as on 2026-12-30 ("the camera now looks -180, wanted 10", 6 to 7 % of the picture usable), so these numbers
compare the sets with each other only, not with that night's table.

| set | round 1 | round 2 |
| --- | --- | --- |
| as the build is (memory 64, rule 0.0015, close-range shading on) | 3.0 %, jumps 0.0 | 4.2 %, jumps 0.0 |
| **close-range shading off** (`...ScreenSpaceBentNormal 0`) | **2.4 %, jumps 0.0** | **3.6 %, jumps 0.0** |
| the reuse rule at 0.0005 | 2.5 %, jumps 0.0 | 7.3 %, jumps 39.4 |
| memory 10 (the game's own), for scale | 5.1 %, jumps 7.5 | 6.3 %, jumps 15.2 |

`shimrun.py <out> 2` (the wall after the door; patches more than 6 % too bright / too dark 6 pictures after the stop):
as the build is 1.9 / 3.0 % then 0.1 / 0.1 %; close-range shading off 0.0 / 0.4 % then 0.0 / 0.2 %; the rule at 0.0005 0.4 / 1.3 % then
0.0 / 0.0 %. After 24 pictures all three are at 0.0 to 0.3 %.

So: **the close-range shading off is the cure to wear**: the glow gone (section 10), the shimmer no worse than the build (a shade
better in both rounds), the wall after the door no worse, about 0.2 ms saved. The rule at 0.0005 brought the shimmer back in one of
two rounds, as 0.001 did on 2026-12-31.
Its look, one pair of finished left-eye pictures in this dark room (`D:/SH2 builds/sh2-170-pictures/sh2-082-shade-on.png`, `-off.png`):
they differ by 0.08 of 255 on average: nothing to see there. On the lit street of section 10 the ground near things was about 2 of 255
lighter with the step off. Not looked at: faces and hands close up, cutscenes, the paused right eye (SH2-045 had the step off from
b109 for that and it was switched back on later: settings.h `BENTNORMAL_OFF = false`; why it went back on is not written there).
To wear it the build needs its own switch: the settings file is only applied when it changes and the game writes its own value back
at loads; tuning.cpp already has the once-a-second keeper for this very setting (`apply_bent_normal`), tied to a constant. NEXT
(a build, b265): a file in the profile that switches the keeper on, off by default, so Tefa can wear it both ways.

## 12. CORRECTION (18:00 to 18:25): THE CLOSE-RANGE SHADING IS NOT THE CURE; b265 BUILT, DISPROVED, TAKEN OUT

Section 10's row "the close-range shading step off: NONE" and the sentence "what is too bright at first is the close-range shading" are
`[disproved]`. That run was taken while `...ScreenProbeGather.Temporal` still stood at 0 from the run before it (the tool's put-back
fault, section 10's last point), so it measured the blend off, not the shading off. The "settled ground 61.6 against 59.4" was the
same mistake. Section 11's shimmer numbers for "close-range shading off" stand as measured, but they answer a question that no longer
matters.

b265 (= b264 + `sh2vr_closeshade_off.txt` holding `...ScreenSpaceBentNormal` at 0, tuning.cpp) was built, installed and run on the real
headset at the town start `[measured 2027-01-01, real headset]`:
- the switch itself works: no file = 1; file there = 0 within 3 s and 0 again 2.5 s after something wrote 1; file gone = 1;
- **the glow is still there with it**: +3.24 / +2.53 of 255 with the file, +2.51 / +1.86 without (n=1 each).
Then each cure again, alone and held, every other setting read back as the mod's own before and after `[measured, n=1 each; n=2 with section 10 where both stand]`:

| what was changed | glow 0.6 s after the hide, left / right | |
| --- | --- | --- |
| the close-range shading off | +2.55 / +2.73 | NOT a cure |
| the reuse rule 0.0005 | -0.75 / -0.80 | no glow (n=2) |
| the reuse rule 0.001 | +2.39 / +2.11 | the glow stays |
| the blend over time off | -0.65 / -0.36 | no glow (no option: the picture is raw) |
| (section 10, clean) memory 10 | -0.2 / -0.0 | no glow |

So what stands: **the uncover glow is the price of the 64-picture memory (b219). It goes with memory 10 or with the reuse rule at 0.0005
(not at 0.001), and both bring the shimmer back** (0.0005: 7.3 % and 39 jumps in one of two rounds, section 11; 0.001: 3.4 to 3.9 %,
note 2026-12-30 section 15). No setting found that removes the glow and keeps the shimmer cure. What the too-bright first light IS,
is not known.
b265 came out of the game folder the same session (`builds.py restore ... 264`; b265 is kept in the build register with its result);
the source is back at b264's; the change is kept as `dev-archive/recon/2027-01-01-uncover-glow/b265-closeshade-switch-not-a-cure.patch`.
Ideas not tried: a memory between 10 and 64 together with a rule between 0.0005 and 0.001; why ground under OUR arms keeps its old
light at all when the arm is a metre nearer than the ground (do the arms write the depth the rule compares?); the same test with
James's own body on the real headset (the pretend one showed none, but it shows none for the arms either).

## 13. WHAT THE GLOW REALLY IS: THE LONG MEMORY SETTLES DARKER THAN A RAW PICTURE (18:11 to 18:45, real headset, the town start, b264)

Tefa, asked "glow or shimmer?": "none unless completely exhausted every try, and even then would try other things ... there might be
wisdom hiding in the early work and also our own faults and mistakes". So the early shimmer notes were read again (2026-12-30 sections
10 to 17, tuning.cpp's own comments on b210 to b221) and the first light of fresh ground was measured by itself.
The headset was lying on Tefa's PC case this evening, whose fans shake it a little (his word): the view trembles slightly, unlike the
pretend headset's.

`rawlevel.py` (scratch tool; the mean brightness of the lower half of each eye's own picture, 4 pictures, arms in view, nothing hidden):
the settled picture, then the same with `r.Lumen.ScreenProbeGather.Temporal.ClearHistoryEveryFrame 1` (every picture raw, no memory).
`[measured 2027-01-01, real headset, n=1 each; the first row n=3]`

| set (held) | settled, left / right | raw, left / right | settled is darker by |
| --- | --- | --- | --- |
| as the build is (memory 64) | 57.9 / 56.2 | 60.5 / 58.5 | **2.5 of 255 (4 %)** |
| light grid 16 | 58.2 / 56.6 | 60.3 / 58.4 | 2.0 |
| close-range shading off | 58.2 / 56.5 | 60.7 / 58.8 | 2.4 |
| probes' smoothing off | 58.3 / 56.6 | 60.9 / 58.9 | 2.4 |
| rays 16 | 58.6 / 57.0 | 61.1 / 59.1 | 2.3 |
| ray ceiling 4 | 58.1 / 56.4 | 60.4 / 58.4 | 2.2 |
| **memory 10** | 60.4 / 58.6 | 60.5 / 58.6 | **0.1** |
| memory 16 | 59.9 / 58.0 | 60.5 / 58.6 | 0.6 |
| memory 24 | 59.4 / 57.6 | 60.2 / 58.2 | 0.7 |
| memory 32 | 58.9 / 57.1 | 60.4 / 58.4 | 1.4 |
| memory 48 | 58.4 / 56.7 | 60.6 / 58.7 | 2.1 |

- **The settled picture is darker than a raw one, and by more the longer the memory.** Only the memory length moves the gap.
- So the uncover glow is fresh ground at the RAW (right) level beside ground the long memory has pulled down; its size (2 to 3 of 255)
  is this gap and its fade is the memory filling. Section 10's "starts too bright" had it the wrong way round.
- WHY a long memory settles darker is `[hypothesis]`: with 64 pictures each new one counts 1/64, and the store's numbers are coarse
  (a small float format), so steps that small are rounded away, downwards. Not proven; no setting for the store's format exists in this
  engine (`r.Lumen.LightingDataFormat`: not found).
- The uncover test with a lower ray ceiling (`MaxRayIntensity` 4): the glow stays (+2.7 / +2.7); with 10 the reading was wild (-13 / -8,
  one run, not trusted).
- **NEW, never tried before: the probes have a memory of their own**, `r.Lumen.ScreenProbeGather.TemporalFilterProbes` (1) with
  `...TemporalFilterProbes.HistoryWeight` (0.5) and `...HistoryDistanceThreshold` (30). Idea: the picture's memory back to the game's
  10 (no gap, no glow) and the probes' memory stronger instead, to calm the shimmer at its source (the shimmer is a probe hitting a
  small bright gap by luck, note 2026-12-30 section 10).
  Measured so far: memory 10 + probes 0.9: the glow +0.14 / +0.44, the gap 0.1; memory 10 + probes 0.95: the glow +0.14 / +0.20.
  NOT measured yet: the shimmer with it (next, `shimplace.py 2` at the garage gap, each set held by a helper against tuning.cpp's table).

## 14. THE PROBES' MEMORY DOES NOT CALM THE SHIMMER; BLUE DARKENS TWICE AS MUCH AS RED AND GREEN (18:23 to 18:40, real headset, `room-after-garage`)

`shimplace.py <out> 2`, one set a run, each held against tuning.cpp's table by `recon/2027-01-01-uncover-glow/holder.py`, SETTLE=12,
2 rounds; patches wandering by more than 1 %, SLOW mean, jumps. The camera again not as on 2026-12-30 (6 to 7 % usable): compare the
sets with each other only. `[measured 2027-01-01, n=2 rounds each, the base n=4]`

| set | over 1 % | SLOW | jumps |
| --- | --- | --- | --- |
| the build (memory 64), first | 0.7 / 3.4 % | 0.158 / 0.182 | 0 / 0 |
| memory 10 | 7.5 / 6.7 % | 0.290 / 0.315 | 0 / 27.5 |
| memory 10 + probes' memory 0.9 | 6.6 / 6.2 % | 0.254 / 0.292 | 7.2 / 0 |
| memory 10 + probes' memory 0.95 | 6.7 / 5.9 % | 0.321 / 0.260 | 13.9 / 0 |
| memory 16 + probes' memory 0.95 | 5.2 / 8.0 % | 0.259 / 0.293 | 0 / 0 |
| the build again, last | 4.7 / 0.7 % | 0.205 / 0.154 | 0 / 0 |

- **The probes' own memory (`TemporalFilterProbes.HistoryWeight`) hardly calms the shimmer**: 6 to 7 % against memory 10's 7 %, the build 0.7
  to 4.7 %. `[disproved as a replacement for the long memory]` The "over 1 %" figure swings a lot run to run here (the build: 0.7 to 4.7);
  SLOW is steadier and says the same (0.15 to 0.2 against 0.25 to 0.32).
- **The colour test of section 13's hypothesis** (left eye's own picture, 6 pictures each, gain 4, a dark room): settled R 12.93 G 11.96
  B 10.37; raw R 13.10 G 12.13 B 10.61. **The settled picture is darker by R 1.3 %, G 1.4 %, B 2.4 %.** Blue loses nearly twice what red
  and green lose. The small float format the engine keeps this light in (11 bits red, 11 green, 10 blue) has blue one bit coarser,
  which is exactly a factor of two. `[measured, n=1 place; supports the hypothesis, does not prove it]`
- So the picture so far: the long memory is right for the shimmer and wrong only because the store it lives in is too coarse for
  steps of 1/64; rounding pulls the settled light down (and slightly towards yellow), fresh ground stands at the true level beside it
  = the uncover glow. Also: with memory 64 the bounce light of the whole game is a few percent darker than the game meant.
- **The cure that would keep both: a finer store for that memory** (16-bit floats instead of the 11/11/10 format), or the same rounding
  done to the nearest value. No setting for it in this engine. It is a change in the exe's Lumen code made by our plugin at start: find
  where the screen probe gather makes its diffuse-indirect history pictures and which format number it passes (`recon/2026-12-31-bounce-light/names.txt`
  already holds the names of this code in the exe), change that number, then prove it: the gap of section 13 gone at memory 64, the
  glow gone (uncover.py), the shimmer as calm as the build (shimplace.py), the frame time and the card's memory no worse.
  Not started. Other things not tried: whether a middle memory (24 to 32) is a fair stop-gap for Tefa's eyes (gap 0.7 to 1.4 of 2.5).
