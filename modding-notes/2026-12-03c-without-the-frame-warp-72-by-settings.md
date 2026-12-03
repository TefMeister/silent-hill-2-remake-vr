# 2026-12-03 late, /ms with Tefa: dropping the frame warp for now, 72 pictures a second by settings instead

Running notes, written during the session; b051 installed, nothing rebuilt yet.

## What Tefa decided (his words)

- The frame warp: "i really think we have to drop the AFW for now. it is great, but just, there is no way to make this
  not noticable is there?" Parked, not removed: the file `sh2vr_nowarp.txt` in the profile keeps it off (warp.cpp).
- DLSS: "i really don't want to go lower than balanced dlss, it really is noticable". Balanced is the floor.
- The bounce light (Lumen's diffuse indirect) off, seen in the prison gun room on the screen and then in the headset:
  "looked really atmospheric and good"; in the headset "yes still good", "smooth", "hands clean".
- BUT the main menu with it off: "straight away the main menu is wrong, it's too bright"; with it back on "the menu
  looks right again". So off is right indoors and wrong under open sky. OPEN: a lever for outdoors.
- The flashlight's shadows off: "fine", "still smooth - i want these shadows kept off please".
- The flashlight's brightness: "25% is the one, keep it" (the game's own: Light 67.2, VeryCloseSpotlight 199.2).
  The game put the brightness back to full by itself once within a few minutes (the shadows stayed off): the mod has
  to hold it, not set it once.
- Virtual Desktop: Tefa runs Ultra and wants to try Medium. Not tried yet.

## Measured

Simulator at 2048 x 2240 an eye (`OpenXR_ResolutionScale=1.6`), the prison gun room (save slot 3), in play, frame warp
off, the plugin's heartbeat. `r.ScreenPercentage` 75 stands for the headset on Ultra with DLSS Balanced, 58 for about
Medium. `[measured 2026-12-03, simulator, n=1 to 2 a row]`

| | ms | a second |
| --- | --- | --- |
| Ultra load, as it is | 19.4 to 19.7 | 51 |
| Ultra load, bounce light off | 13.6 to 13.7 | 73 |
| Ultra load, bounce light off + six small ones | 12.2 | 82 |
| Medium load, as it is | 16.4 | 61 |
| Medium load, flashlight shadows off + six small ones | 14.6 | 68 |
| Medium load, bounce light off | 11.2 (the simulator's 90 Hz ceiling) | 89+ |

The six small ones: `r.Shadow.MaxResolution 1024`, `r.ContactShadows 0`, `r.VolumetricFog.GridPixelSize 12`,
`r.AmbientOcclusionLevels 0`, `r.Lumen.Reflections.Allow 0`, `r.ShadowQuality 3`.
The flashlight alone (A/B/A, n=2): its shadows 1.2 ms; its bounce (IndirectLightingIntensity 0) nothing.
`r.Lumen.ScreenProbeGather.ScreenTraces 0` with the bounce light kept: 1.8 ms (n=1), picture not looked at.

**The real headset (Quest 3, Virtual Desktop Ultra, 2688 x 2880, DLSS Balanced, warp off, bounce light off), the gun
room, Tefa wearing it** `[measured 2026-12-03, n=1 run]`: about 15.1 ms (66 a second) with the flashlight's shadows on;
13.9 ms (72, the headset's rate) once they were off. The simulator's 73 was too kind by about 10%.

## Mistakes

- The first run's numbers were read on PRESS ANY BUTTON TO PLAY (run-sim.ps1's Enter keys did not pass it; Tefa's
  screenshot showed it). KNOWN.md warns of exactly this. `toplay.py` reaches play and says so: use it, and look once.
- A one-at-a-time settings run drifted (base 19.7 at the start, 16.9 at the end, every value back): single readings
  are not to be trusted, A/B/A only.
- `r.ScreenPercentage` in sh2vr_devcvars.txt is put back to DLSS's own value at start: set it live.

## Dead ends on the outdoor brightness so far

- `r.SkylightIntensityMultiplier` 0.3 and 0.05 on the main menu: "exactly as bright as before" `[disproved, Tefa, n=2]`.
- `SetIntensity(0)` on the sky light of `AtmospheresCtrl_C`: reads 1.0 again 2 s later (the controller owns it).
- Not tried: the controller's own override (`OverrideGlobalSettins`, its `OverrideData`), the mood presets
  (`SilentHillAtmospherePresets`), a cheaper bounce light kept on outdoors only.
