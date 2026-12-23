# Research index

**Last `/gr` pass: 2026-12-23 — CHECK-IN.** Inbox empty. Flickering grass (F-489) is a known fault of the flat game too, tied by Digital Foundry to its Lumen lighting: one short topic with a cheap flat check. UEVR quiet (praydog's, SH2R-UEVR and PureDark's unchanged); joeyhodge's fork made three releases (OpenVR parity, Unreal 5.9), nothing for this game.

_Previous: **Last `/gr` pass: 2026-12-12 — CHECK-IN.** The worker way (SH2-049): Epic's forum confirms the render graph asked for the one-thread way by design, and that the worker way pays only with fewer, bigger lists (try `r.RDG.ParallelExecute.PassMin`/`PassMax` with the three bytes in); SH2-061: mainline UEVR is only four commits past PureDark's base, one a gamma-hook fix that names this game (a wrong function-table slot written on every start), and joeyhodge's fork added an opt-in guard for stale right-eye frames; two topics, two pointers in `engine-research/inbox/`._

_Previous: **Last `/gr` pass: 2026-11-28 — CHECK-IN.** Inbox empty. UEVR quiet: no praydog/UEVR commits since 11-24, newest nightly still 01143 (2026-08-30). Nothing new._

_Previous: **Last `/gr` pass: 2026-11-25 — CHECK-IN.** Inbox empty. UEVR quiet: no praydog/UEVR or joeyhodge fork commits since 11-20, newest nightly still 01143 (2026-08-30); praydog's SH2R-UEVR unchanged since 2024._

_Previous: **Last `/gr` pass: 2026-11-21 — CHECK-IN.** joeyhodge's UEVR fork stopped tearing UEVR down at process exit (2026-11-19, unreleased): destroying it then released graphics objects after the game's threads were gone, a plausible source for our quit crashes in no library; AFW beta.6, UEVR-nightly 01143 and both SH2 packs unchanged; one topic._

_Previous: **Last `/gr` pass: 2026-11-14 — FULL.** Nothing new for our open rows: PureDark's AFW is still v1.0-beta.6 (branches unchanged since 10-30), UEVR-nightly still 01143, praydog's and jbusfield's SH2 packs unchanged; joeyhodge's fork added opt-in OpenXR wait-only pacing for D3D12 native stereo and a world-locked movie layer for one other game (11-12/13), Virtual Desktop's newest is still 1.34.22 (10-22, nothing on frame warp), and no public report of a warp crash under Virtual Desktop or a dead A button at this game's main menu `[measured 2026-11-14, API; web searches n=3]`._

_Previous: **Last `/gr` pass: 2026-11-11 — FULL.** The quit abort inside the OpenXR Simulator (code 7) matches its own preview thread, a static `std::thread` joined only in `xrDestroyInstance` since v1.6.0 (unfixed on master; the fork's v1.5.1 has no such thread); the UEVR crash at `+0x1503df` still has no upstream change or public match; master also lifts the 4096 picture cap for Direct3D, unreleased._

_Previous: **Last `/gr` pass: 2026-11-07 (estate sweep) — CHECK-IN.** For Gold Digger's crash dumps: UEVR nightly (01143, 08-30), the AFW release (beta.6, 08-13) and both SH2 packs have not changed, so the quit crash of 11-06 on did not come with a UEVR update; beta.6 ships as two different dlls (nightly- and joeyhodge-based), so name ours before reading the offset; no public report matches either crash. One topic, pointer in `engine-research/inbox/`._

_Previous: **Last `/gr` pass: 2026-11-01 (estate sweep) — CHECK-IN.** One search on the frame rate halving of 2026-10-31: nothing public ties the 21 Sacraments patch (bigbullet3, Nexus; aimed at the ray-tracing workload) to a 30 fps cap; the game itself locks cutscenes to 30 `[reported]`. Nothing else new._

_Previous: **Last `/gr` pass: 2026-10-26 (estate sweep) — FULL.** Folder created this pass. The button layer's open question is answered from UEVR's source: C++ plugins edit the pad before the Lua scripts, so the pack's own pad writes land on top of ours; the game's default buttons, the shadow flags, and the state of every bundled part also checked._

Status tags: 🆕 new · 👀 being looked at · ✅ used / confirmed · ❌ dead end.

| Date | Topic | Status | Summary |
| --- | --- | --- | --- |
| 2026-12-23 | [Flickering grass is reported in the flat game too, and blamed on its lighting (F-489)](topics/2026-12-23-flickering-grass-is-reported-in-the-flat-game-too.md) | 🆕 | A cheap check that says whose fault it is: same spot, flat, headset layer off. If it flickers there, it is the game's, not ours. |
| 2026-12-12 | [The render graph's one-thread way is on the public record, and the knobs that make the worker way pay](topics/2026-12-12-the-render-graph-worker-way-in-public.md) | 🆕 | 2023 forum: RDG's `bParallelTranslate` always false (our 0x3fea038 find, seen in Epic's source); 2025/2026 Epic replies: parallel translation costs submit and card time until the lists are fewer and bigger. With the three bytes in, raise `r.RDG.ParallelExecute.PassMin`/`PassMax` (both in this exe) and count lists at the town. Pointer in `engine-research/inbox/`. |
| 2026-12-12 | [What a newer UEVR would bring (SH2-061)](topics/2026-12-12-what-a-newer-uevr-would-bring.md) | 🆕 | Mainline is four commits past AFW's base; #433 fixes a gamma hook that writes into a wrong function-table slot, naming Silent Hill 2; AFW lacks it. Check our UEVR log for a failed search before "Hooked FRenderTarget!". joeyhodge's 12-11 release adds an opt-in guard against stale right-eye frames under the Native Stereo Fix. Pointer in `engine-research/inbox/`. |
| 2026-11-21 | [joeyhodge's UEVR fork skips UEVR's teardown when the process exits](topics/2026-11-21-joeyhodge-uevr-skips-teardown-at-process-exit.md) | 🆕 | Commit 51ef1b0 (11-19, not released): the static destructors released Direct3D 12 objects after `ExitProcess` had killed the game's threads (a driver hang in their case); read one of our `0xC0000409` / 0xa quit dumps for UEVR's detach path. Nothing else upstream changed. |
| 2026-11-11 | [The quit abort inside the OpenXR Simulator is its own preview thread](topics/2026-11-11-the-quit-abort-is-the-simulators-preview-thread.md) | 🆕 | Since v1.6.0 a static `std::thread` is joined only in `xrDestroyInstance`; a quit without it aborts (code 7, CRT linked into the dll). Unfixed on master; fork v1.5.1 lacks the thread. UEVR `+0x1503df`: nothing upstream again. Master lifts the 4096 cap for D3D, unreleased. Pointer in `engine-research/inbox/`. |
| 2026-11-07 | [The quit crash and the UEVR crash of 11-05/06: nothing upstream changed](topics/2026-11-07-the-quit-crash-and-the-uevr-crash-nothing-upstream-changed.md) | 🆕 | No UEVR, AFW or SH2-pack change since August/October; AFW beta.6 comes as two dlls; no matching public report; SteamVR beta 2.19.1 breaks UEVR menus (not our runtime). Bisect our own 11-05/06 changes. |
| 2026-10-26 | [UEVR runs the C++ plugins' pad callbacks BEFORE the Lua scripts'](topics/2026-10-26-uevr-runs-cpp-plugins-before-lua-on-the-pad.md) | 🆕 | One callback list, called in order; plugins register at start-up (in file-name order), Lua at the first frame and again after every "Reset scripts", so Lua always edits last. Turn the pack's pad writes off and do the whole layer in C++. Pointer in `engine-research/inbox/`. |
| 2026-10-26 | [The game's default pad layout, from public control guides](topics/2026-10-26-the-games-default-pad-layout-from-public-guides.md) | 🆕 | Inventory = View, map = D-pad Up, back = B, quick turn = RB, heal = Y (hold for the syringe); from search extracts of two guides, to confirm live. |
| 2026-10-26 | [Shadows for a hidden head and for held weapons: the standard Unreal recipe](topics/2026-10-26-shadows-for-hidden-body-parts-and-held-weapons.md) | 🆕 | `bCastHiddenShadow` and a shadow-only body copy; read the weapon mesh's and the flashlight's shadow flags live first. |
| 2026-10-26 | [Prior art, where it stands, and a command-line route for the window](topics/2026-10-26-prior-art-state-and-a-command-line-window.md) | 🆕 | Every bundled part is on its newest version; `-windowed -ResX=1280 -ResY=720` instead of trusting the ini. |

## How to add a topic

1. New file in `topics/`, named `YYYY-MM-DD-short-slug.md`.
2. One row added to the table above, newest at the top.
3. Status tags change only here, by the research session; the modding side sends its verdicts through [`inbox/`](inbox/).
