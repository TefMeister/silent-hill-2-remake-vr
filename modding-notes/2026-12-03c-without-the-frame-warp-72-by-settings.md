# 2026-12-03 late, /ms with Tefa: dropping the frame warp for now, 72 pictures a second by settings instead

Written during the session and finished at its end. **b052 is installed and saved, unworn.**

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

## The town: the bounce light off takes the fog away (why it is switched by place)

The town start (save slot 0), simulator, pictures of the game window `[measured 2026-12-03, n=2 A/B/A]`: with
`r.Lumen.DiffuseIndirect.Allow 0` the whole fog is gone and the street stands clear and bright (mean brightness 72
against 61; the picture differs 17 to 36 times its own noise). The fog is lit by the bounce light; nothing else lights
it. So "off" is for places without that fog only.

Looked for a cheaper bounce light that keeps the fog `[measured, n=1 each, the town]`: screen traces off, probe
downsample 64, octahedron 4, bent normal off, mesh SDF traces off, radiosity off, jitter width 0: each 0.0 to 0.5 ms
of 17.4, none worth having. The 4 ms is not in those knobs. `ShowFlag.LumenGlobalIllumination 0`: nothing (shipping
build). `r.Lumen.TranslucencyVolume.Enable 0` alone: 0.9 ms and a darker fog.
Tried to light the fog by hand with the bounce light off: `SetVolumetricFogEmissive` on the fog component reads back
zero and the picture does not change `[disproved as called, n=3 strengths]`; the weather controller
(`AtmospheresCtrl_C`, a `SHPostprocessingCtrl`) owns these values. Its `OverrideGlobalSettins` and the preset tables
(`SilentHillAtmospherePresets`, `SilentHillPostprocessOverrides`) were not tried.

The town at the headset's load, bounce light ON, frame warp off (simulator 1280 x 1400, `r.ScreenPercentage` 120 for
Ultra with DLSS Balanced, 89 for Medium; `[measured, n=1 to 2]`; the simulator read about 10% too kind in the gun room):

| | ms | a second |
| --- | --- | --- |
| Ultra-like | 21.0 | 47 |
| Ultra-like + the six small ones | 17.2 | 58 |
| Medium-like | 16.3 | 61 |
| Medium-like + the six small ones | 13.9 | 72 |

So outdoors is the hard case: 72 there needs Virtual Desktop on Medium AND the six small ones, and even that is
without margin. Tefa has not seen the six small ones or Medium yet.

## How the mod tells the place (b052, bounce.cpp)

The game does not say "indoors". Its weather controller sets the fog for each place (moods `Location_CityFW`,
`Location_InteriorFW`, ...; no field says which is current), and the fog component says it `[measured at two places]`:

| | town start | prison gun room |
| --- | --- | --- |
| FogDensity | 0.015 | 0.05 |
| FogHeightFalloff | 0.2 | 2.0 |
| VolumetricFogExtinctionScale | 2.32 | 0.29 |
| VolumetricFogDistance | 7000 | 4500 |

b052 reads `VolumetricFogExtinctionScale` once a second (controller from the static
`PostprocessingCtrlActor.GetAtmosphereController`, then its `ExpHeightFog`): under 0.6 the bounce light goes off, over
0.9 it stays on, nothing changes in between, two checks in a row must agree, no pawn (menu, loads) = the game's own.
Every switch is logged with the value: `bounce: the bounce light OFF (thin fog: indoors; the fog's thickness reads
0.29)`. **Two places are not a rule**: the otherworld, the apartments, the hospital, rooms with windows are unread.
`sh2vr_bounce.txt` in the profile: 0 the game's own, 1 by the fog, 2 always off.

## The flashlight (b052, torch.cpp)

`Flashlight_BP_C` (a `SHFlashlight`): `LightMain` (67.2), `VeryCloseSpotlight` (199.2), `CloseLight`, `BackLight`;
the game drives the brightness itself (a fade-in when it comes on: 7.7, then 67.2; a flicker near monsters by curves).
b052 looks at the main and very-close lights every frame: a value that is not ours is taken as the game's own and a
quarter of it put in its place, so the game's own changes still show, dimmer. `SetCastShadows(false)` on the main
light every 2 s. In the log: `torch: light 0: the game's 67.2 -> 16.8`. `sh2vr_torch.txt`: `share shadows_off`
(`1 0` = the game's own). The town start has no flashlight yet (James gets it later): nothing is done there.
`[verified-live 2026-12-03, simulator, n=2 starts: 16.8 / 49.8, CastShadows false]`

## The frame warp (b052, warp.cpp)

`WARP_AUTO_ON` is false: the warp stays off unless a file `sh2vr_warp.txt` is in the profile. Everything built for it
(the stand-in call, our what-moves picture, the patch repaint, the probe) stays in the build and idles.

## Checked on the simulator, b052

The gun room: warp off, bounce OFF by itself, flashlight at a quarter without shadows, 11.2 ms at the simulator's own
size. The town start: bounce on, the fog there. **Not established:** anything in the headset on b052; the look at a
door between a thin-fog and a thick-fog place (the switch is sudden); the rate outdoors on the real headset.

**Unexplained, not from b052:** in the night's first town run the map in James's hands, his hands and the bush were
lit as if by a light at the camera (mean brightness 61); in four later runs they were dark (38 to 46), on b051 and on
b052 alike, with the new features on and switched off by their files. Console toggling of the bounce light does not
bring it back. The game's own fill light (`SHcharacterLight_B_BP_C`: a spot of about 1100 and a
"FlashlightOffSupport" point light of 15) is there and visible in the dark runs. Which state Tefa sees in the headset
is not known.

## More mistakes of mine

- `import toplay` runs it (no main guard): a helper that only wanted its Enter key drove the game into play.
- A close of the game was asked for seconds after Tefa said he would leave it running; it was refused, rightly.
- `hold.py` (the live flashlight holder) survived three restarts of the game and held its values in runs where I had
  forgotten it: stop helpers before the next experiment.
