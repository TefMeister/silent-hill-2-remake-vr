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
