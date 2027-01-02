# 2026-12-26c: the performance breakdown at the car park [SH2-163]; the game's own card timer found; the window flips at start were OURS (F-706)

/lm, Fable, the Build PC, 23:25 to 00:25, the REAL headset on the desk (Quest 3, Virtual Desktop, 72 a second), b199 (b200 not installed, on
purpose: what Tefa plays was measured). Tefa: "is this doable ... to take the game apart in ways that gives us exactly the numbers for what
costs how much"; "please get the breakdown of each setting, headset is connected"; later "please just do the car park and save your findings".
Three starts, each closed by the game's own quit; saves put back (14 files the same by hash); the dev settings file byte for byte as before.

Tools and raw results: `dev-archive/recon/2026-12-26c-breakdown/` (`place.sh`, `breakdown.py`, `gputime.py`, `settings_now.py`, `quit.sh`,
the two car-park tables, the thread readings, `cvars-in-play.json`). The reader's two files are in `engine-research/inbox/` (kept for the next
session to fold in: 110 rows of earlier measurements; the card timing read in the exe).

## 1. The game's own whole-frame card timer `[verified-live 2026-12-27, n=1 start, about 150 readings]`

The reader found it in the exe, the live session read it: a 32-bit count at `exe + 0x82D09C0`, in units of the double at `exe + 0x8065310`
(1e-07 s here); neighbours in the same units: render thread `exe + 0x827068C`, RHI thread `exe + 0x8270690`. It is ALIVE under the injector:
14.2 to 14.8 ms at the car park where the frame is 15.8 to 16.1 ms. `gputime.py` reads it (the load address from Windows' module list, the
bytes through the connector; nothing attached).
- It does not stop at the headset's pace: with the frame held at 13.90 ms it read 6.25 ms. So it measures what the frame-time cannot.
- The older estimate (frame x the card's load from nvidia-smi) under-reads big savings: 4.3 ms where the timer says 6.6. `[measured, n=2]`
  Why is `[hypothesis]`: the load stays high while the card serves the headset's stream.
- About 1.5 ms of each frame is NOT in the engine's card time (15.8 against 14.3): the injector's and the headset stream's share, and
  waiting. Not split.
- No per-step timer exists in this shipping exe (`r.GPUStatsEnabled` absent, ProfileGPU prints nowhere) `[inferred-static, the reader]`:
  splitting the frame further needs our own timestamp queries (suggested: in `cmdcount.cpp`, which already sees every draw by stage and eye).

## 2. What each part costs at the lookout car park (`very-beginning-car-park`, standing, A/B/A, the engine's card timer)

`[measured 2026-12-27 00:00 to 00:19, real headset, n=1 A/B/A each; readings scatter by about 0.3 ms, so rows under 0.4 are "nothing seen"]`
The card's time as it is: 14.2 to 14.8 ms (frame 15.8 to 16.1; the headset needs 13.9).

| part switched off (or changed) | card ms saved | of the card's 14.4 |
| --- | --- | --- |
| bounce light (`r.Lumen.DiffuseIndirect.Allow 0`) | **6.55** | 45 % |
| reflections (`r.Lumen.Reflections.Allow 0`) | 1.16 (the base moved 2.2 ms in this row: weak) | 8 % |
| fog (`r.VolumetricFog 0`) | 1.07 | 7 % |
| the see-through lighting grid (`r.Lumen.TranslucencyVolume.Enable 0`) | 0.76 | 5 % |
| all shadows (`r.ShadowQuality 0`) | 0.57 (run 1, by the load estimate: 0.93) | 4 % |
| ambient occlusion (`r.AmbientOcclusionLevels 0`) | 0.51 | 4 % |
| bloom (`r.BloomQuality 0`) | 0.45 | 3 % |
| **all six big parts off together** | **8.11** (to 6.25 ms) | 56 % |
| inner size 58 -> 50 % | 0.83 | |
| inner size 58 -> 67 % (DLSS Quality) | -0.95 (costs) | |
| view distance 2 -> 1 | 0.22 | |
| nothing seen (under 0.4): contact shadows, grass and foliage, clouds and sky, hair, skin scattering, lens flare / depth of field / sharpen, see-through surfaces at half size, texture filtering 8 -> 4, Nanite coarser, light reach 3 -> 1 | | |
| OUR savings undone (reflections as the game's, bounce grid 16, distance-field shading on) | 0.25 / 0.32 / 0.04: nothing seen | |

- **The sum.** Card 14.4 ms = bounce light and the other five lighting parts 8.1 ms + **6.25 ms that is left with all of them off**
  (the world's shapes and surfaces drawn for two eyes, the upscaler twice, the picture effects at the headset's full size). On top, about
  1.5 ms of frame outside the engine's card time. The singles add up to 10.6, more than the 8.1 together: the parts share work.
- **The bounce light is nearly half the card's frame here.** Its fine settings gave nothing on 2026-12-26 afternoon (rays, probes, budget,
  reach), so the lever is not a quality step. Not tried: its picture at half size by its own switches, an update every second frame.
- **Our own speed rows are worth nothing at this spot** (no puddles, no mirror-like ground in view): their gain, if any, is elsewhere.
  They are the suspects for the kitchen glass noise (SH2-159): undoing them may cost little. One spot, n=1.
- The inner size is a weak lever here: 26 % fewer pixels saves 0.8 ms; so about 3 ms of the frame follows the inner size, the rest does not.
- The mod's own code: 0.63 to 0.67 ms of processor time a frame (its `cost:` line), not card time.
- Who holds the frame: the card (97 % load); the RHI thread 11.8 ms of work a frame (74 % busy), no thread at its limit.
- Run 1 (23:30 to 23:51, the window at 1920x1080, the load estimate only) is kept beside it: `breakdown-very-beginning-car-park-run1-window-1920.tsv`.

## 3. The settings the running game really has (`settings_now.py`, `cvars-in-play.json`) `[measured 2026-12-26 23:31, in play, car park]`

- Every quality group at 3 (the highest): view distance, anti-aliasing, shadows, bounce light, reflections, post-process, textures, effects,
  foliage, shading. So the menu's "step 1" for shadows, textures, effects and shaders is NOT a lowered setting by the engine's count.
  Material quality level 1 (high), detail mode 2.
- Upscaler: DLSS on, inner size 58 % (Balanced), preset 5, its own sharpening 0, the tonemapper's 0.25. Each eye 2112 x 2304.
- Ray tracing: off everywhere.
- Shadows: quality 3; maps up to 1024 (this PC's dev file; the build's own value not read) and 2048 for the sun's, 2 cascades; virtual
  shadows off; contact shadows on; distance-field shadows on.
- Bounce light: Lumen, software tracing, probe grid 32 (ours; game 16), screen traces on. Reflections: Lumen, half size (ours), roughness
  cut-off 0.25 (ours), no screen traces (ours); `r.SSR.Quality 3`.
- Textures: filtering 8x; memory 4096 MB; no mip bias.
- Fog: on, cells 8, depth 96. Clouds and sky on.
- Off: motion blur, depth of field, lens flares, colour fringing, film grain. On: bloom 4, light shafts, the adapting exposure (quality 2).
- This PC's dev file on top (not in the build): view distance 2, light reach 3, 300 surface captures a frame.

## 4. The window flipped at every start, and it was OUR helper (F-706) ``[measured 2026-12-26]` (read from the logs, n=4 starts; the cure NOT yet seen)`

Tefa, 23:55: "game keeps swapping between full screen and windowed while starting"; "this has happened many times".
- The injector's log shows it: the back buffer goes 1920x1080 <-> 3440x1440 up to 12 times in a start, 6.3 s apart, and lands on either.
- The cause: `launch.py` posts Enter every 6 s until the menu is up, and `frontback.py` (since 2026-12-25) taps the ALT key to hand the front
  window back to the person. Alt + Enter is the game's own full-screen toggle. Each toggle also rewrites the game's settings file
  (`FullscreenMode`, the sizes): an edit of that file made with the game closed was gone 40 s into the next start.
- Cured in `tools/sim/frontback.py` and `quietkey.py`: the unlock key is now 0xE8 (a code nothing uses). **Not yet seen over a start.**
- Before 2026-12-25 the same flips are on file from other causes (KNOWN.md: the game rewrites its window mode after a console quit).
- The game's real store of its screen mode is `SaveGames/<id>/PlayerProfile.sav` (GFXSettings inside: Windowed, with a size), not the ini.
- **What it means for old numbers:** runs since 2026-12-25 landed in either window mode by chance. Whether the mode changes the frame's cost
  was NOT measured (a guess for the "base moved about 1 ms between starts" of 2026-12-26). First thing to measure next time.

## 5. Not established

- Any spot but the car park (the town start was broken off after one row: bounce light 5.5 ms of 13.0 there, window in full screen).
- Anything while moving. Every row is n=1.
- What is in the 6.25 ms that is left, and in the 1.5 ms outside the engine's card time.
- Whether the window's mode costs frame time.
- The flat-screen yardstick ("this game at 4K takes about 10 ms on such a card") was said from memory, not looked up.

## 6. The recordings of the run (Tefa: "please save the whole length of the gameplay video ... until it ends")

All three starts, both views each, copied to this PC's clips folder under `silent-hill-2-remake-vr/breakdown-run-2026-12-26/` (six files,
about 5.2 GB): 23:28 to 23:51 (car park run 1), 23:52 to 23:56 (the town start, broken off), 23:57 to 00:20 (car park run 2).

## 7. The bounce light taken apart on the PRETEND headset (01:28 to 02:05; Tefa's headset had run flat) [SH2-168]

Tefa: "can you run these tests on the pretend headset to see the performance gain with half bounce light and every other frame".
Car park, standing, `bounce.sh very-beginning-car-park sim`, the engine's card timer. The pretend headset draws 1440 x 1584 an eye
(47 % of the real one's pixels) and has no stream: the card's frame is 11.3 to 11.9 ms there. Only the differences count.
`[measured 2026-12-27, n=1 A/B/A each; scatter about 0.4 ms, the B readings ran about 0.3 high in the quiet rows]`

- **This engine version has NO "half size" and NO "every other frame" switch for the bounce light** (the list of its settings
  in the exe: `strxref.py list r.Lumen.ScreenProbeGather`; the half-size integration came in later Unreal versions) `[inferred-static]`.
  What exists was switched one by one:

| the bounce light's part | card ms saved |
| --- | --- |
| the whole bounce light off (yardstick) | 4.57 |
| see-through lighting grid off | 1.03 |
| far-light store off (`...ScreenProbeGather.RadianceCache 0`) | 0.80, and 0.85 again in a set |
| no extra probes at edges (`AdaptiveProbeAllocationFraction 0`) | 0.46 alone; nothing in a set of three |
| rays per probe 64 -> 16 | 0.39 alone; nothing in a set of three |
| full-size jitter off | 0.22 |
| nothing seen: detailed tracing off, screen traces off, the close-range shading step off, the scene's light refreshed half or a quarter as often, surface captures 300 -> 60, a quarter of the far probes a frame, smoothing passes 3 -> 1, probe smoothing over time off, probes half as dense again, the card's second queue, trace reach half, and a "cheap set" of five of these together | |

- **So the bounce light's 4.6 ms does not sit in anything its switches reach**: not the rays, not the probes, not how often the scene's
  light is refreshed. What is left is the part with no switch: laying the light onto every pixel of both eyes, and the blend over time.
  `[inferred from the table]` A gain there needs the engine's own code changed (a half-size integration of our own), or fewer pixels.
- "Every other frame" was not testable as asked. The nearest things (the scene refreshed half as often) saved nothing.
- **The game's quality groups by the engine's `sg.` names do NOTHING here**: each group 3 -> 1 alone, all of them 3 -> 1, all 3 -> 0:
  0.0 to 0.3 ms, inside the scatter `[measured, n=1 each]`. The values read back changed, the picture's cost did not: the game does
  not take its quality from these groups. Its own menu levels live in its profile (`Adv_ShadowQuality 1`, `Adv_TextureQuality 1`,
  `Adv_EffectsQuality 1`, `Adv_ShadersQuality 1`, preset `High`, marked custom).
  ⚠️ **This withdraws section 3's first point**: "every quality group reads 3" says nothing about the game's real level. Whether the
  menu's step 1 is Medium (of Low / Medium / High) is NOT known; one look at the game's graphics menu settles it. What the game's
  own Low and Medium cost has therefore NOT been measured.
- F-668 (the crash in play, SH2-145) was seen a SECOND time: 01:24, two minutes into play on the pretend headset at the car park,
  standing; the injector's last line names exe + B8574F again (the log is kept on this PC only, beside the other raw recon of this game, folder `2026-12-26c-breakdown`: an injector log carries this PC's folder names and does not go into the repo). The next start ran 40 minutes clean.
- F-706: two starts with the changed helpers each show ONE window size in the injector's log: fixed.

## 8. Five rough presets [SH2-167] (`dev-archive/launcher/presets/`)

Tefa: "make rough presets already, considering our pc the Beefy tier and doing others accordingly". Max, Beefy (= the mod as it is),
Strong, Mid-tier, Weak, in the plugin's settings-file format, every line with what it does and what it measured. **Not tested as
sets, not worn, not in the launcher.** Built only from switches measured this night and on 2026-12-26; the game's own menu levels
and the headset's picture size are outside them (the README there says what is missing).

## 9. Tefa's ideas of the night, each with its ID

- SH2-165: the injector's share of the frame trimmed or made part of our mod. Said to him: it cannot be melted into the game's program;
  the 1.5 ms is work (two eye pictures handed over, the monitor copy, the stream), to be measured part by part.
- SH2-166: bounce light only off the things that are looked at. Said: possible per object, expected small (the cost is per pixel).
  Section 7 supports that reading.
- SH2-167: presets and a manual INI in the installer (section 8).
- SH2-168: the bounce light at half size / every other frame (section 7: no such switches; needs our own code).
