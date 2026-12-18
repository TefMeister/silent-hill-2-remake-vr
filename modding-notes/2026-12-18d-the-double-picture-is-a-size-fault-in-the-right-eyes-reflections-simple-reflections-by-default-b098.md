# 2026-12-18 evening (/ms, Fable, real headset, Tefa wearing; b097 -> b098): the double picture is a SIZE fault in the right eye's Lumen reflections; simple reflections are the default now

Session 16:50 to 18:10. Virtual Desktop on Godlike (3072 x 3264 per eye, render target 6144 x 3264), DLSS Balanced
(inner picture 58 %). Five starts (run 1 by mistake on the pretend headset, closed at once). Logs kept:
`D:\claude video game stuff\logs\silent-hill-2-remake-vr\2026-12-18-ms-double-picture-evening\` (run3-log.txt = the long run;
run5 = the capturer crash). A working recording of run 3 exists (17:13 on). Tefa's pictures:
`Pictures\Screenshots\VirtualDesktop.Android-20261218-171433.jpg` (the mess, 58 %), `Screenshot 2026-12-18 172337.png`
(the mess with its sharp line, 58.33 %), `VirtualDesktop.Android-20261218-173813.jpg` (simple reflections, wires in a puddle).

## 1. The double picture [ID SH2-045]: what the switches said

All by Tefa's word; every switch through the connector's console and read back.

### Main menu, inside the first 3 minutes (run 2, menu up 16:59:58; "now it's properly seen")

| switch (one at a time, then put back) | his word |
| --- | --- |
| `r.Lumen.Reflections.ScreenTraces` 0 -> 1 | "here" |
| `r.Lumen.Reflections.RadianceCache` 1 -> 0 | "still there" |
| `r.Lumen.Reflections.BilateralFilter` 1 -> 0 | "still there" |
| `r.Lumen.Reflections.ScreenSpaceReconstruction` 1 -> 0 | "still there" |
| `r.Lumen.Reflections.DownsampleFactor` 1 -> 2 | "still there, colourful bits dissapeared - they appeared in the last 2 tests" |
| `r.Lumen.Reflections.Temporal.MaxFramesAccumulated` 32 -> 2 | "still there" |
| `r.Lumen.Reflections.Allow` 1 -> 0 (17:02:26) | "gone now" |
| `r.Lumen.Reflections.Allow` 0 -> 1 (17:02:41) | "back" |

Then "gone by itself" at the menu (the known 3-minute clearing; menu up 16:59:58). After it had cleared: "i cannot trigger
it anywhere in the game".

Note: at the menu `DownsampleFactor` read 1 and `MaxRoughnessToTrace` read 0.4 although `tuning.cpp` asks for 2 and 0.3:
the tuning table is not in force at the menu (or is put later). Not looked into.

### In play, loaded straight after a start (run 3, menu up 17:13:48, in play about 17:14:30): far stronger

Tefa: "it's like a flat picture ... that i can still look around in, and it's opacity turned down to like 20%"; "a copy of
where i'm looking in the game world"; "always in right eye so far". In play on this start it was not a faint double but a
wrecked picture (pink and white sparkles, black blocks, a green or purple wash): the same kind of damage as
`r.Lumen.Reflections.Temporal 0` gave on 2026-12-18 night, but with Temporal at 1 and every setting at its usual value.
It stayed for the whole run (25 minutes): in play it does not clear by itself `[verified-live, n=2 nights]`.

| switch | his word |
| --- | --- |
| `Reflections.Allow` 0 | "gone" |
| `Reflections.Allow` 1 | "back" |
| `MaxRoughnessToTrace` 0.4 -> 0.01 (console; set_cvar did not take a fraction) | "still here" |
| `Temporal.DistanceThreshold` 0.03 -> 0.00001 (history thrown away nearly always) | "still here, but looks different, not so bright" |
| `MaxRayIntensity` 100 -> 0.5 | "still here and same" |
| `r.ScreenPercentage` 58 -> 62.5 | "colours just went, double picture still here" |
| 62.5 -> 58 | "colours and double pic now" |
| 58 -> 100 | "super slow framerate, but clear picture" |
| 100 -> 80 | "they came back, colours and double", "everything has a purple glow" |
| 80 -> 58.33 | the sharp line "moved to the right and everything has a green glow" (his picture: the line at 71 % of the width) |
| -> 90 | "thin strip on the far left, line moved left"; the double picture "on both" sides of the line |

### What that adds up to

1. `[verified-live 2026-12-18, n=3 off/on pairs over two nights]` Both faults live in the Lumen reflections: off = gone,
   on = back, at the menu and in play.
2. `[verified-live, n=2 (2026-12-04 and tonight)]` Both vanish at an inner picture of 100 %.
3. `[verified-live, n=1 each]` Not the reflections' screen traces, radiance cache, bilateral filter, spatial
   reconstruction, downsample factor, frame count, roughness limit or ray brightness cap. Since capping the ray brightness
   changed nothing and throwing the history away only dimmed it, the damage is added AFTER the rays are traced.
4. **The coloured mess has a sharp left-to-right line, and the line follows the inner size** `[measured from his picture
   at 58.33 %; his word at 80 % and 90 %]`. Prediction: the mess covers the right eye's columns whose place in the
   double-wide inner picture is left of column 3072 (the right eye's unscaled start = half the render target). Share of
   the eye that is mess = (1 - p) / p for an inner size p: 58.33 % -> 71.4 % (his picture: the line at 1370 of 1920 =
   71.3 %), 80 % -> 25 %, 90 % -> 11 % ("thin strip on the far left"), 100 % -> 0 (clean).
5. **The double picture covers the whole right eye at any inner size below 100 %**, on both sides of that line.
6. The colours come and go with small size changes (58 yes, 62.5 no, 58.33 yes, 80 yes): not understood. 62.5 % makes
   each eye 1920 x 2040; "a clean multiple of 8" does not explain it (58.33 % = 1792 x 1904 is one too).

`[hypothesis]` The reflections' temporal step (the blend with the stored previous frame) reads or bounds the right
eye's history with the eye's UNSCALED rectangle (3072..6144) where the scaled one (about 1784..3566) belongs. Read at the
wrong scale the history is a flat second picture; where the read falls outside the "valid" area (left of 3072) the
no-history path runs, which in this game gives the sparkle (as `Temporal 0` does everywhere). The left eye is safe
because its unscaled rectangle contains its scaled one. On the pretend headset the eyes are not drawn in one frame (the
2026-12-05 jitter finding), which would be why it does not show there. NOT explained by this: why the menu clears after
3 minutes, why play showed the strong form tonight and a faint one on other nights.

### The frame snapshot: two roads closed

- `pixtool attach` to the running game: refused ("Process not launched for GPU Capture").
- `pixtool launch` of the game's exe: the game quits within seconds, no crash report (run 4).
- Our own loader (`dev-archive/tools/pixload/`: an .asi for the game's ASI loader that loads `WinPixGpuCapturer.dll`
  before the D3D12 device exists, only when `pixload.on` lies beside it): the capturer LOADED before d3d12.dll (its log),
  the game came up, and **the injector crashed 8 s after its entry** while looking for the render target's native
  resource (`StereoStuff.cpp`: "Encountered bad function pointer at index 12 before finding GetNativeResource";
  dump `SHProto-Win64-Shipping.exe.6944.dmp`) `[verified-live, n=1]`. PIX wraps the D3D12 objects and the injector walks
  their tables: a PIX capture and this injector do not go together. Taken out of the game folder the same session
  (the source and its log kept in `dev-archive/tools/pixload/`). RenderDoc and Nsight wrap the same way: not tried.

NEXT (desk, no game, `GATE: PD`, `MODEL: FABLE`): find the reflections' temporal step in the game's exe (the strings
`HistoryScreenPositionScaleBias`, `HistoryUVMinMax`, `SpecularIndirectHistory`, `ReflectionTemporalReprojection` lead
to it), read which rectangle and which buffer size it uses for a second view, and compare with the public UE 5.1 source
(`LumenReflections.cpp`, `UpdateHistoryReflections`) and with later engine versions' fix, if there is one. If the
hypothesis holds: the cure is a patch of that one step from the plugin (or the right rectangle written into the right
eye's view state each frame); say which step runs last. A second way to look without PIX: the plugin's own command-list
hooks (`cmdcount.cpp`) can log every viewport and scissor of one frame.

## 2. Simple reflections are the default now [ID SH2-045] (b098)

With `r.Lumen.Reflections.Allow 0` the engine's screen reflections take over. Tefa in the town: "with the reflections off
i can clearly see power line reflections in the puddles, but my head, when looking down takes all the reflection with
it"; asked whether that can be kept without the fade: no, that kind of reflection copies from the picture already drawn
for the eye. His choice: "yes, simple reflections now and keep hunting the real fault, go with 3".
Later, the same evening: "when reflections were off, windows had that one eye saw the reflection, the other didn't kind
of eye difference" (each eye mirrors its own picture: the known price of screen reflections, the reason
`ScreenTraces 0` was chosen on 2026-12-05).

- This PC's `sh2vr_devcvars.txt`: `r.Lumen.Reflections.Allow 0` added (backup beside it, `.bak-2026-12-18-...`).
- `tuning.cpp` ROWS: the same row, so every build from b098 has it. It comes out when the fault is cured; the power-line
  stand-in (SH2-065) is for the Lumen reflections and waits for that.

## 3. The vault's stray frame is gone on b097 [ID SH2-008]

Tefa: "the stray frame is not there anymore" (vaults looking left, b097 = the recentre held one tick).
`[verified-live 2026-12-18, n=1 wear, several vaults]`.
**New fault [ID SH2-071]**, the same vaults: "i'm going through the left side of the wall again"; "i couldn't see James
body, so my view"; "when i tried it before today, it worked perfectly, when you asked me to test it, then it went through
the wall, so in the course of changing the double vision fault it seems to have changed". At that time: inner size 58 %,
`Reflections.Allow 0`, nothing else changed from the start values. No switch of tonight touches vaults that I know of;
the vault lines of run3-log.txt (about 17:33 to 17:38) are not read yet.

## 4. Shadows of moving things stay; "less to draw" becomes a weaker-PC setting [ID SH2-070] (b098)

Tefa: "no armory test needed, i think the game has to have those shadows, but, this is one setting that we need for the
launcher to be ticked on or off for weaker pc's, so please save it as a mod setting". (SH2-048's armory flip is
answered by that.)

- `settings.h` `LESSDRAW_LEVEL` 2 -> 1. `tuning.cpp` DRAW_ROWS regrouped: level 1 = the savings nobody sees (no decal
  mask step, off-screen Nanite materials skipped); level 2 = the weaker-PC setting (+ no shadows of moving things from
  fixed lamps, no per-object shadow pass); level 3 as before. `sh2vr_lessdraw.txt` (one number) still flips it live.
- Still to build: the launcher's tick box that writes that file.

## 5. b098

b097 + sections 2 and 4. Built 17:56, installed, saved as `reflections/v0.1.0-b098`. Unworn as a build; both settings
were worn live on b097 tonight. `[compile-verified]`

## 6. Small things

- A Desktop shortcut "Silent Hill 2 VR (real headset)" (the launcher, `play --no-install`), asked for by Tefa. Not tried.
- `recon/2026-12-09f-first-person/launch.py` starts the PRETEND headset unless the word `headset` is given: tonight's
  first start went there by mistake. Worth turning round (the real headset as the plain default) or a loud first line.
- A crash dump was written at 17:48:08 when run 3 was closed by its own quit (`...25900.dmp`): the known crash on quit.
