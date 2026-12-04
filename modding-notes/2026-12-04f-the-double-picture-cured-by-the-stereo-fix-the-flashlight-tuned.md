# 2026-12-04 late: the double picture cured by the stereo fix; the flashlight tuned live; what is left (/ms, Opus, Tefa in the headset)

b057 worn, then **b058** built and installed after the game was closed (unworn). Virtual Desktop on Godlike for the tests
(Medium hid the double picture: Tefa, "no, but maybe as i'm using medium VD preset").

## The double picture (SH2-017, SH2-042): CURED by `VR_NativeStereoFix`

Tefa's screenshot in the main menu on Godlike: the restroom drawn twice, faint copy over the other, and a hard straight
edge about seven-eighths across the eye. The 2026-11-13 test, live, his word after each `[verified-live 2026-12-04, n=1 each]`:

1. `r.ScreenPercentage 100` (DLSS at full inner size): gone. Back at 58: back ("yes"). The inner-size cut confirmed.
2. 50 %: not judged cleanly (he saw the switch happen mid-look); back to 100: gone.
3. `VR_GhostingFix` off: "same".
4. `VR_NativeStereoFix` on, live: "seems fixed, nothing in the main menu looks wrong". With it on from the start
   (config.txt, restart): main menu "yes gone".

b058: the launcher writes `VR_NativeStereoFix=true` with its start values every start (`launcher/src/settings.h`
START_SAFE), the plugin's start-safe list too (`native/src/settings.h`). Frame time in play on Godlike 18.4 ms: NOT
comparable; measure on his normal preset next time.

## The right eye brighter (SH2-035, still open; Fable)

Tefa: "left eye is how the game should look, right eye is brighter and the fog is off as well in the right eye - not off
as in gone, but way further and looks different"; at the bench and map near the start: "the bin, the trees behind it,
map is the same in both eyes"; "some puddles are different - the reflection in them, but some fog is fine, some is
off"; nothing doubled, only brightness. Same with the stereo fix on or off. Tried live, none cured it
`[verified-live 2026-12-04, n=1 each]`: `r.Lumen.ScreenProbeGather.ScreenTraces 0`; `r.EyeAdaptationQuality 0`
("can't see the fog so bright", still differs); `r.VolumetricFog.TemporalReprojection 0` ("brightness still off",
shimmer "really bad"); `r.ReflectionMethod 0`. `r.DynamicGlobalIlluminationMethod` already 0 at that spot (the bounce
light's place rule). All put back (`sh2vr_devcvars.txt` restored from its `.bak-2026-12-04-before-ghost-test`).
Next: one frame of each eye in a capture, compared pass by pass (fog, sky light, exposure, translucency).

## The flashlight (SH2-038)

- In the hand and staying, LT only in the hand or at the shoulder: good.
- The beam was ~50 degrees left of the controller: tuned live in `sh2vr_torchhand.txt` to yaw 0.28 (was -0.59); "looks good".
- The body in the hand ~20 degrees too far right: turned live on the Mesh's RelativeRotation (the pack gives 78.4, 58.4
  right). Resets on every new take: b058 `turn_body()` holds pack yaw + `TORCH_MESH_YAW_EXTRA` (-20).
- The dark spot in the middle of the beam is the game's lens pattern (Tefa: "it's by design ... there is a mod for it"):
  gone with LightMain's `IESTexture` (`Arrow_Up`) and `LightFunctionMaterial` (`Flashlight_03_A_LightFunction_Mat`)
  cleared; "it's perfect right now, just needs to be dimmer". Back on a new take: b058 clears both every 2 s.
- Brightness: 15 % tried, Tefa "20% brightness is what i'm after": `TORCH_SHARE` 0.20.

## The buttons (SH2-037, SH2-039)

Pause + X twice, dodge and flashlight right after, run only on the left stick click: "all good". Menu button tap =
inventory, hold = pause: good. Left for SH2-037: X in a cutscene, the inventory, a puzzle screen.

## The red edge (SH2-036)

Tefa's two game options (his screenshot): **Low Health Vignette** and **Splatter Vignette**, both Off in the game's menu.

## Ammo counter (SH2-041)

Tefa: "pulled back about 5cm, up 3cm and to the right 4 cm". Written live as `1 -1 10 6 0 180 0 0.05 8` in
`sh2vr_ammocounter.txt` (from the start `1 4 6 3 ...`; assumed forward/right/up are the 2nd-4th numbers); the game was
closed before he looked. Unchecked.

## Holsters and health (SH2-040), new asks

- Melee at the right back: works.
- The drink should come on RG RELEASED inside the left hip zone (not while held); the syringe only once the hand LEAVES
  the zone with RG still held.
- RT does not use them: they go away, the med count shows, the number does not change.
- The melee swing "whoosh" muted (only the swing; hits on enemies and walls stay): "it plays on many occasions".
