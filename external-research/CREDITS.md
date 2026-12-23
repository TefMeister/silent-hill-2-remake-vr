# Credits

Every source this research folder draws on, credited by name. If you should be credited here and are not, or want
something corrected or removed, open an issue on GitHub and we will fix it as soon as we can. We honour requests from
rights holders.

## The game itself

SILENT HILL 2 (2024) — Konami, developed by Bloober Team. A legitimate copy is needed to use anything here.

## Prior art, tools, and research

| Source / Work | Creator(s) | Link |
| --- | --- | --- |
| UEVR (Universal Unreal Engine VR mod: plugin loader, Lua API, C++ plugin wrapper) | praydog | https://github.com/praydog/UEVR |
| UEVR nightly builds | praydog | https://github.com/praydog/UEVR-nightly |
| UEVR AFW build (the fork this project is tested with) | PureDark | https://github.com/PureDark/UEVR |
| SH2R-UEVR (`sh2r.dll`, motion controls for this game) | praydog | https://github.com/praydog/SH2R-UEVR |
| SH2_UEVR (the first-person VR mod this package is built on) | jbusfield | https://github.com/jbusfield/SH2_UEVR |
| Unreal Engine API and command-line documentation | Epic Games | https://dev.epicgames.com/documentation/en-us/unreal-engine/command-line-arguments-in-unreal-engine |
| First-person shadow recipes (forum and AnswerHub threads) | Unreal Engine community | https://forums.unrealengine.com/t/how-do-you-setup-a-first-person-game-but-still-use-the-third-person-mesh-for-shadowing/285114 |
| Silent Hill 2 Remake control guides | Prima Games; AMK Station | https://primagames.com/tips/silent-hill-2-remake-complete-controls-for-pc-and-controller · https://amkstation.com/complete-guide-to-silent-hill-2-remake-controls-for-pc-and-game-controller/ |
| News on VRified Games' Silent Hill (1999) VR project (checked, not this game) | Outlook Respawn | https://respawn.outlookindia.com/gaming/gaming-news/vrified-games-reveals-silent-hill-vr-mod-with-motion-controls |

The project's own credits (LukasBlaster7, VynnGfx, and the people credited inside jbusfield's scripts) are in the
repository's main [CREDITS.md](../CREDITS.md).

## Missing from this list?

If you, or someone whose work you know, contributed to or inspired anything here and is not credited, please open a
GitHub issue on this repo and we will correct it as soon as possible.
- **bigbullet3**: the 21 Sacraments patch for Silent Hill 2 (Nexus Mods), as described by Wccftech and DSOGaming (2026-11-01 check).
- **PureDark** (UEVR AFW fork: releases and branches), **joeyhodge** (UEVR fork, `ue57performance`), **praydog** (UEVR, UEVR-nightly, issues #16 and #452; SH2R-UEVR issues), **Egon1978** (UEVR #452, the SteamVR beta report): the 2026-11-07 crash check — https://github.com/PureDark/UEVR · https://github.com/joeyhodge/UEVR · https://github.com/praydog/UEVR
- **elliotttate** (OpenXR Simulator, the original: source at v1.7.1 and master, release notes, commit messages) and **webhead2oo9** (its fork, release v1.5.1): the 2026-11-11 quit-abort check; **praydog** (UEVR's OpenXR runtime source), **PureDark** and **joeyhodge** (forks re-checked) — https://github.com/elliotttate/OpenXR-Simulator · https://github.com/webhead2oo9/OpenXR-Simulator
- **PureDark**, **joeyhodge** (fork releases of 2026-11-12/13: wait-only pacing, movie layers), **praydog**, **jbusfield** (packs re-checked), **guygodin** (Virtual Desktop release notes, 1.34.22): the 2026-11-14 check-in — https://github.com/joeyhodge/UEVR/releases · https://github.com/guygodin/VirtualDesktop/releases
- **joeyhodge** and **arhan-mopic** (UEVR fork commit 51ef1b0, the process-exit teardown, 2026-11-19), **PureDark**, **praydog**, **jbusfield** (re-checked, no change): the 2026-11-21 check-in — https://github.com/joeyhodge/UEVR/commit/51ef1b0
- **ssentinel96** (2023 forum question on the render graph's parallel translate flag), **Lance Chaney** and **Luke Thatcher** (Epic, replies on parallel translation and command-list splitting, 2025 and 2026), the posters of both Epic forum threads, and **indxzero** (UE 5.4.4 console-variable wiki): the 2026-12-12 worker-way check — https://forums.unrealengine.com/t/why-parallel-translation-of-rhi-command-is-implemented-but-not-come-into-effect-on-all-platforms/1204370 · https://forums.unrealengine.com/t/why-paralleltranslate-made-our-game-slower/2653204 · https://forums.unrealengine.com/t/worse-gpu-performance-on-rtx3060-after-migration-from-ue5-5-to-ue5-7/2834437 · https://indxzero.github.io/ue544cvarwiki/
- **Remleo** (UEVR PR #433, the gamma-hook fix naming Silent Hill 2), **praydog** (UEVR master, the barrier fix and UESDK update), **joeyhodge** (UEVR fork commit 4c6a656, the stale-eye submit guard, and release of 2026-12-11), **PureDark** (AFW branch compared), **jbusfield** (re-checked, no change): the 2026-12-12 check-in — https://github.com/praydog/UEVR/pull/433 · https://github.com/joeyhodge/UEVR/commit/4c6a656 · https://github.com/PureDark/UEVR/tree/AFW

## Sources (2026-12-23)

- **Wccftech**, reporting **Digital Foundry**'s analysis of the PC version: https://wccftech.com/silent-hill-2-remake-pc-is-yet-another-unreal-engine-case-of-stutter-struggle/amp/
- **joeyhodge**, UEVR fork, releases of 2026-12-14 to 12-19
