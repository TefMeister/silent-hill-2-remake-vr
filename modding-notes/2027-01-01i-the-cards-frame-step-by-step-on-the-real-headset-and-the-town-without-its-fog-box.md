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
