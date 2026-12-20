# 2026-12-20h: /ms, b131 to b137: the moves in James's own body, the cutscene fades, the one-eye ghost behind glass

Session 21:17 (2026-12-20) to 00:15 (2026-12-21), Build PC, Opus, Tefa in the headset (Quest 3, Virtual Desktop).
Builds installed in turn: b131 (worn), b132, b133, b134, b135, b136, b137 (installed at the end). Logs kept:
`D:\claude video game stuff\logs\silent-hill-2-remake-vr\2026-12-20-ms-b131-evening\run-b131..b137-log.txt`.
Saves: town-start-big-map, then first-encounter-autosave-a behind Continue; Tefa's own saves put back at the end (by hash).

## 1. Passed and closed on Tefa's word `[verified-live 2026-12-20, n=1 each]`

- SH2-086 menus as room screens: main menu "menu stays put", pause menu "all good, stays put" (pack config `uevr_ui_headLockedUI` false).
- SH2-085 door push by hand: "doors work and it's all good as it is".
- SH2-084 the shadow from the first-encounter window light: "full body" (but no weapon in it: SH2-094).
- SH2-088 vaults in James's own body: b131 showed the coat for a frame or two and, after control came back, only his
  left hand, driven by the right controller, for 2-3 s. Cause in the log: b131 kept his arms and hid ours through the
  2 s wait + 1 s glide back. b132: our VR arms back when the move is over; his body invisible for the first 0.1 s.
  Tefa: "vault feels amazing now!"
- SH2-093 squeezes and crawls the same way (b133), crawl eye point 7 -> 15 cm, squeeze 0 -> 10 cm up (b134), and the
  squeeze view glides 10 cm along James's velocity and back on a half sine over 2.0 s (b135; a squeeze lasts about
  2.0 s, 8 of 8). Tefa: "sqeeze and crawl and vault are really good now".

## 2. The cutscene in and out (SH2-092), step by step

Tefa's idea (22:1x): freeze the last gameplay frame and fade it, the flat cutscene already playing; at the end a black
before the end and the world in over about 3 s; the skip ring dimming the picture.
- The game draws ONE picture at a time: either the frozen world or the cutscene camera, never both, so "the cutscene
  already playing on the panel with the frozen frame behind it" cannot be built as such `[inferred]`.
- b134: freeze fade 0.6 -> 1.5 s (too slow: "it freezes everything and everyone in it"; also a bug: the 1.7 s freeze
  used up the 1.5 s black give-up, so the start faded back in once: fixed in b135 by zeroing the look timer).
- b135: freeze fade 0.1 s, no clear hold; `sh2vr_cutlastframe.txt` "2" (world runs) + `sh2vr_nocutpause.txt` (cutscene
  runs behind) in the profile: the sound carries on. Tefa: "the fade out from gameplay is the best i think we can ask for".
- End: b134's 1.2 s fade-out at 1.5 s left: "fade out from cutscene worked well!"; b136 0.1 s out, world in 1 s.
  Flickers in the black: b137 sets the black again every frame in that state. STILL flickering on b137 (Tefa, 00:1x).
- Skip: the ring widget `BaseSkipWidget_BP_C` (a UCWProgressWidget, float `Percent`) NEVER moved: no line in any run.
  b135 timed the held button instead. Log 00:07: the game's skip lands 3.0 s after the press that works; two holds of
  3.0 and 3.4 s on Martin Street did NOT skip at all `[measured 2026-12-21, n=3 holds]`. Tefa: works in one of three.
- Tefa's spec for the next build (00:1x), on the board under SH2-092: black at once at the start with sound and game
  running until the flat screen is up; at the end black (or WHITE outdoors, matching the game's own white fades in fog)
  held without any glitch until control is back, then 2 s fully dark and 1 s fade in.

## 3. The one-eye ghost behind glass (SH2-091, F-491)

Tefa: a beam seen through the flower shop's frosted glass "shows up in one eye and not the other"; some shadows "seem
to come from different angles". Live switches, Tefa's word each, NONE cured it `[verified-live 2026-12-20, n=1 each]`:
the simple reflections, `r.DisableDistortion 1` (glass bending off), UEVR's `VR_NativeStereoFix` on (Tefa remembered it
curing this; it did not), `r.Lumen.ScreenProbeGather.ScreenTraces 0`, `r.ContactShadows 0`. Already off: Lumen reflection
screen traces, virtual shadow maps. UEVR draws both eyes in one pass (`VR_RenderingMethod 0`). RE7's 2026-10-30 eye fix
was per-eye BRIGHTNESS under Single Frame Multipass, not this. Next: a FABLE job with both eye pictures (eyeshot).

## 4. Smaller

- The black loading rectangle (SH2-089): with menus as room screens the game's load fade is a screen-sized panel that
  goes black before the world around it does; to be synced (darken the world with the panel).
- The curtains swing at 30 fps (SH2-095): `a.URO.Enable 0` live did not change it. Parked ("not that important").
- 36 s pause at a cutscene's end on b131 = Tefa's Alt-Tab (the game pauses without focus); our 5 s black gave up then.
- Gold Digger inbox folded: the 0xA0 crash at exe+0x2AE8984 is TEN crashes (2026-10-31 to 12-19).
- The Oblivion performance fix's Nexus permissions (ask first for modifying, converting, AI use, forks) are stricter
  than its GitHub MIT: ideas only, no code of theirs, until the author says yes (note 2026-12-20d section 5).

## 5. Not established

- Whether b137's every-frame black reaches the end flickers at all (Tefa still saw flickers; their source is unknown).
- What the skip ring's real progress is, and when a hold counts for the game.
- The weapon disappearing in moves (SH2-097): who hides it.
