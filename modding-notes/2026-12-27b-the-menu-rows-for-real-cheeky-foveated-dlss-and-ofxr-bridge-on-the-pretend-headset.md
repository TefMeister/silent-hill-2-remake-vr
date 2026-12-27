# 2026-12-27b: the menu rows for real (Low, Medium, High), Cheeky Foveated DLSS and OFXR-Bridge on the pretend headset

/lm, Fable, pretend headset at 2044 x 2249 an eye (the injector's config.txt 1.42), the car park (`very-beginning-car-park`),
11:29 to 12:20. Builds b202, b203 (Cheeky in), b204 (Cheeky out = b202). IDs: SH2-170, SH2-074, SH2-075.

Tefa, 11:35: "please try high then next time and see if there is much difference. next things to try are OFXR and cheeky
foviated dlss"; then: "please do them all in the pretend headset first, so i can compare all of them, as i am fairly
confident now that on it's own, this game just refuses to run at a constant 72fps and look good throughout"; of the tools:
"once gone through the download checks and come back clean, please add these tools to the Lanes optional installs"; and
"dlssg_for_sm86 mod by sdli1995 ... with the Cheeky UEVR Plugin. put it through the checks and add it to Lanes if it's clean".

## 1. CORRECTION: section 12's "all four rows on Low: nothing to gain" (note 2026-12-27) is WITHDRAWN `[disproved 2026-12-27]`

Those runs were plain Medium. **The game takes its menu levels from GameUserSettings.ini** (the GFXSettings line, the same
`Adv_...` names) and writes PlayerProfile.sav from it; a change in the profile alone is ignored and overwritten at the start.
Proof: 0 console variables differed between "Low", "High" and Medium while only the profile was changed; with the ini
changed 15 (Low) and 31 (High) differ. `tools/profile_set.py` now changes both and shows both.

## 2. The four rows (Shadows, Textures, Effects, Shaders) for real `[measured 2026-12-27, n=1 start each, 3 readings each]`

| rows | frame ms | card ms (frame x load) | the game's own card counter |
| --- | --- | --- | --- |
| Low (0) | 13.9 to 14.05 | 13.35 to 13.5 | 12.2 to 12.6 |
| Medium (1), Tefa's | 15.6 to 15.7 | 15.0 to 15.1 | 13.9 to 14.6 |
| High (2) | 16.8 to 17.1 | 16.25 to 16.5 | 15.1 to 15.9 |

Low is about 1.6 ms under Medium, High about 1.3 over (the base wanders by up to 0.6 between starts: n=1 start each).
On this picture size Low sits at the 72-a-second pace (13.9).

What each step changes in the engine (`cvardiff.py diff medium realLOW / realHIGH`):
- Medium -> Low (15): material quality 2 -> 0, fog cells 8 -> 16 pixels, see-through lighting grid 48 -> 32 and its blur off,
  refraction quality 2 -> 0, anisotropic materials off, anisotropy 4 -> 2, particles (Niagara 2 -> 1, spawn rate 0.5 -> 0.25),
  sky and atmosphere samples halved, SSGI 2 -> 1, hair samples 4 -> 1.
- Medium -> High (31): bounce-light probes twice as dense (`ScreenProbeGather.DownsampleFactorProxy` 32 -> 16), far-store
  probes 16 -> 32, radiosity probes denser, short-range shading on, 3 shadow cascades instead of 2, reflections at full size,
  fog cells 8 -> 7, material quality 2 -> 1, detail mode 1 -> 2, anisotropy 4 -> 8, see-through lighting grid 48 -> 64.
- (So the mod's dev file already runs some of these apart from the menu: note the values in cvars-in-play.json.)

The look, full-size pictures at the same spot (lmh-car.png, lmh-trees.png, lmh-ground.png): High and Medium are next to
the same here; Low loses the car's dirty-glass windscreen (plain dark glass), is a touch darker on the ground (58 against
61 of 255) and has the coarse fog cells Tefa found swimming (12 "swam"; Low is 16). `[measured, n=1 picture each]`
**Open, the next job:** Low in parts. Each of the 15 settings alone through the dev file (A/B/A at Medium), to keep the cheap
invisible ones and leave material quality and the fog cells at Medium.

## 3. Cheeky Foveated DLSS 0.7.0 (SH2-074) `[measured 2026-12-27, pretend headset, n=1 start each]`

- In: the maker's UEVR zip (sha256 7f630339...2194d, = GitHub's own digest) into the profile (plugins/CheekyFoveatedDLSS.dll,
  plugins/CheekyFoveatedDLSS/, scripts/cheeky_foveated_dlss.lua) + its OpenXR layer by CheekyOpenXRSetup.exe (Inno Setup,
  /VERYSILENT; PC-wide, HKLM, "Cheeky OpenXR Support"). Download door: YELLOW (scanner clean, a test certificate only, not on
  our list); Tefa's tick "Both". Off until `data/cheeky.txt` says `disableMod=0`.
- It runs beside our mod on PureDark's build: loaded, foveating (its log: centre 1124 x 1012 at 460,618 of each eye, edges
  890 x 979), eye calibration learned after one failure ("no_consistent_eye_pair"), no crash in three starts.
- **Before / with / before:** card 15.05 to 15.1 ms (frame 15.65 to 15.7) with it switched off; **15.5 to 15.6 (frame 16.1 to
  16.2) with it on at its defaults** (centre 55 % x 45 %, fixed, edges DLAA at 0.75); the b202 Medium run before it 15.0 to
  15.1. At inner 50: 14.67 on, 14.28 off. **About 0.45 ms SLOWER, no gain** (the two states are separate starts: n=1 each).
  As expected from our own measure: the upscaler is a small part of this game's frame.
- Drawbacks seen: slower at defaults; a PC-wide OpenXR layer that loads into every VR game; its layer's uninstaller would
  not run silently (exit 1: wants a Yes click), so **the layer is still installed** (Windows Settings > Apps > Cheeky OpenXR
  Support). The look of the edges: NOT judged (Tefa's eyes; one picture c-on.png kept). Smaller centres / cheaper edges not
  tried.
- Out again: the three profile items removed (b204), its ini, log and cheeky.txt kept in the holding folder.

## 4. OFXR-Bridge 0.5.1 v1344 (SH2-075) `[measured 2026-12-27, pretend headset, n=1 start]`

- The maker's signed zip (sha256 fec09e67...3f6358, = GitHub's digest; the tray exe's signature valid, "Open Source Developer
  Julien Choulet"), unpacked in the holding folder, the tray app started from there. Door: YELLOW, Tefa's tick "Both". It
  registers three per-user OpenXR layers while it runs and takes them away when it closes (checked: 0 left).
- **It runs beside our mod, defaults (Hybrid, 2X):** its status file: the game 44.7 to 45.2 frames a second, **90.3 to 90.4
  shown, display 90 Hz, latency 50.3 to 50.6 ms**, generating true, deep pipeline true. Our heartbeat: 22.2 ms a frame,
  steady. Before it (b202, Medium): 15.6 to 15.7 ms = 64 a second, uneven against a 72 or 90 Hz display. So it holds the
  game at half the display's rate and fills in: on the real headset at 72 Hz that would be 36 drawn, 72 shown, with
  13.9 ms of spare card time per drawn frame (room for High, or the bounce light untouched).
- Drawbacks: 50 ms delay by its own count; smearing on fast things and hands NOT judged (cannot be on the pretend headset);
  Virtual Desktop's own smoothing must be off with it; a beta. No crash, no start trouble, nothing of ours changed.
- Closed by a close request to its tray app; layers gone.

## 5. dlssg_for_sm86 0.4.3-bugfix2 (sdli1995): checked, NOT installed, NOT testable here

Door: YELLOW for the page (110 days old, 6,540 stars) and for the zip (sha256 032735c0...bc0860 = GitHub's digest; scanner
clean, no maker's signature). 145 MB: a proxy version.dll plus NVIDIA's own nvngx files (310.9) and closed kernel files; its
own C++ is MIT, the bundled binaries are not, the repo has no licence file GitHub recognises: **it could never be shipped by
us, only fetched from the maker's page on the player's yes.** It unlocks frame generation on RTX 20 / 30 cards; this PC has a
5080, which has it already, so its purpose cannot be tested here (the Workshop PC's card would decide). Its readme warns:
single-player only, never with anti-cheat. In the holding folder, unopened.

## 6. For Lanes (asked by Tefa; NOT done in this window)

"add these tools to the Lanes optional installs" once clean. None came back GREEN: all three are YELLOW (nothing found, but
unsigned or test-signed and not on our list). Another window is adding "tools from other makers" to Lanes 0.143.0 (DLSS
Swapper, geo-11) and holds unreleased commits in the Lanes working copy: this window did not touch Lanes. The facts for the
list: Cheeky v0.7.0 git 02545c5e2c30a84e207d119e50aab09a96a102db; OFXR-Bridge v0.5.1 git 4fdc5ffe5232e4337c5ccf63c2f9e672910b6ad2;
dlssg_for_sm86 0.4.3-bugfix2 git cb1d61005d26d69d525da5f8d639ec9157a28d5c; zip digests above.

## 7. LOW IN PARTS (12:24 to 12:45, one start, A/B/A each through the dev file) `[measured 2026-12-27, n=1 each unless said]` [SH2-170]

`low-in-parts-very-beginning-car-park-sim-2044.tsv`. Card ms saved (frame x load) / by the game's own counter:

| what Low changes, alone | saved |
| --- | --- |
| **the game's atmosphere level 2 -> 0 (`r.Atmosphere.Quality`)** | **+1.53 / +1.37; again +1.56 by the counter (n=2)** |
| atmosphere level 2 -> 1 | nothing (-0.22) ; 2 -> 3 (High's value): nothing |
| fog cells 8 -> 16 | +0.45 / +0.48 |
| see-through lighting grid 48 -> 32 | +0.08 ; its blur off: nothing |
| material quality 2 -> 0 (live, twice) | nothing (-0.04, -0.08): may only take at a start, NOT settled |
| refraction, anisotropic materials, texture filtering, particles, SSGI, hair samples | nothing (each inside +-0.25) |
| the three sky sample counts (64 -> 32, 64 -> 32, 2 -> 1) | nothing each |
| all of Low by console variables | +1.47 / +0.98 |
| Low WITHOUT material quality and fog cells | +1.72 / +1.57 (frame 15.65 -> 13.90: the 72 pace) |

**So nearly all of Low's 1.6 ms is ONE setting: `r.Atmosphere.Quality 0`.** It is the game's own variable (no other
variable changes with it: cvardiff 1 differs), read by the game's sky. The look, four pictures taken within a minute
(atm-compare.jpg: 2, 1, 0, 2 again; sky-compare.jpg): at 0 the sky is paler and flatter, the dark moody cloud layer becomes
a plain light one with small specks; ground, trees, car, hands unchanged (whole-picture brightness 76.5 against 78.1).
The engine's own cloud settings are not it: volumetric clouds off +0.17, cloud ray samples 768 -> 256 / 128 and shadow
samples 80 -> 24: nothing. NOT worn; whether the plain sky is acceptable is Tefa's call (it is the largest single saving
found for the car park: with the far store in one frame of 4 or 8 and fog layers 48 it adds up to 2.3 to 2.8 ms, more than
the 1.3 to 2.1 needed). It is in the Strong, Mid-tier and Weak presets since today.

## 8. Cheeky Foveated DLSS, THE FAIR RETRY (12:52 to 13:16; `cheeky_retry.sh`) `[measured 2026-12-27, alternating starts]` [SH2-074]

Tefa: "any idea why cheeky foveated dlss ran slower? by all means it should run better ... maybe something spoled the
test?"; "yes please retry cheeky with the newer dlss model too". Section 3's "0.45 ms slower" was two single starts, inside
the drift between starts: **withdrawn as a finding**. The retry: centre 40 % x 35 % (its log: 817 x 788 of each eye),
edges at half size, fixed centre; on and off in alternating starts, two readings each:

| start | card ms (frame x load) |
| --- | --- |
| 1 ON | 15.22, 15.27 |
| 2 OFF | 15.02, 15.05 |
| 3 ON | 15.15, 15.20 |
| 4 OFF | 15.40, 15.45 |

**With the game's own DLSS (3.7, model 5): no difference that can be told** (ON 15.15 to 15.27, OFF 15.02 to 15.45).
With NVIDIA's 310.7 in (starts 5 and 6): the same at model 5 (ON 15.33 to 15.45, OFF 15.06 to 15.41); **the heavier model
11 (K), timed A/B/A inside each start, costs +1.05 ms with the whole picture and +0.42 ms with Cheeky foveating it**: it
takes about 0.6 ms off the newer model's price `[n=1 A/B/A each]`. So in this game Cheeky is not a way to 72; it is a way
to afford the newer DLSS model. Whether that model looks better worn was not judged. Drawbacks as in section 3, plus:
its on/off switch is not reachable from our connector's Lua (no dispatch_custom_event there), only from its own menu or a
restart with data/cheeky.txt. Its layer was installed and uninstalled twice today, each with Tefa's Yes click; it is OFF
the PC now, its files out of the profile, the game's own DLSS file back (hash checked).

## 9. The launcher's window and the Vanilla switch (written 12:30 to 13:20) [SH2-171, SH2-172, SH2-173, SH2-174, SH2-175, SH2-146]

Tefa, 12:40: "ofxr bridge and AFW will have to be optional in our installer - if you can then after this test, make the
basic version of it that has the option to run the game as Vanilla, which will have no new guns, or... The twisted
nightmare - won't call it Visceral, that is for RE games only - which will have our own changes included. then add the 5 pc
strength options, loosely for now taking into account how the game runs on our settings. then add OFXR and AFW as optional.
and a separate button that opens a txt file so people can tweak their own settings." 13:05: "even if there is no gain,
please add the cheeky foviated dlss to the installer as well, it is a well known thing that people will ask for i'm sure."

- **The mod (b205, installed):** `native/src/gameprofile.h/.cpp`: `sh2vr_profile.txt` in the profile, first word `vanilla`
  or `nightmare`, read once at the start; no file = nightmare. Behind it: the new guns (newgun.cpp's tick and draw,
  newgun_lying.cpp's pickup reach). `[verified-live 2026-12-27, pretend headset, n=1 start each]`: with the file the log says
  "profile: VANILLA ..." and holds 0 newgun lines; without it "THE TWISTED NIGHTMARE ..." and 39. In play both times
  (13.8 and 13.5 ms a frame at the pretend headset's own size). NOT looked at in the picture (that no gun lies in the
  world); nothing else of ours is behind the switch yet. tests/gameprofile_test.cpp (7 checks).
- **The launcher (built, NOT packed, NOT installed anywhere):** `launcher/src/choices_text.h`, `choices.h/.cpp`,
  `menu.h/.cpp`, main.cpp; the readme's new section says what each choice does. `[compile-verified]` + by hand in a
  `--test-root` folder `[measured, n=1 each]`: first choice writes the switch file, the warp file and the Strong preset as the
  settings file; the same strength again leaves an edited settings file alone; a new strength keeps the old file beside
  it; Cheeky's three files placed from the holding folder and taken out again; a test `play` says OFXR-Bridge would be
  started; `uninstall` undoes 5 record lines. The window opens with the remembered choices (picture: launcher-window.png in
  the pictures folder). 32 test programs pass (choices_test: 10 checks).
- **Not done / open:** nobody has clicked the window's buttons by hand; PLAY from the window and OFXR-Bridge's real start
  through the launcher were not run; the presets are still rough drafts (SH2-167); the game's own quality menu is not part
  of a strength; pack.sh copies the presets but no package was made.

## 10. Also today

- Tefa, 12:35, of the power lines (SH2-065): "the wires looked superb, i only saw wire reflections in the car park, then
  road to town and town itself there were none i could see later". The painted-wires table in the profile does hold the
  town's cable meshes (401 meshes, WestCity and EastCity among them) `[measured]`, so the miss is not a short table: to be
  found.
- Lanes (unreleased 0.143.0, one local text commit, the Lanes window told): every new game is made to run in the
  background right after the window (`/lm` step 3b); the music is no longer muted as a first job. Tefa's standing rules
  file says the same since 13:10.
