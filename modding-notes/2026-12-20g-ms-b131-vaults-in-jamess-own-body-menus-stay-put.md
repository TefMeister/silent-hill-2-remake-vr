# 2026-12-20 evening, /ms (Opus, Build PC): b131, vaults in James's own body; menus stay put; tests saved for later

Rows `[ID SH2-088]`, `[ID SH2-086]`. Desk work only: Tefa had to leave before wearing anything (*"i can't be on the pc
just yet, please save all the tests for the next sh2 run"*). Nothing was launched. Next prompt: `claude-memory/next/
silent-hill-2-remake-vr.md`, prompt AA.

## 1. SH2-088: vaults and climbs in James's own body (b131, built, installed, NOT WORN)

Tefa 2026-12-20: *"can we hide VR arms and use James real arms and body visible while vaulting? if not, then completely
turned off for now"*.

What was there before (b079-b130) `[inferred-static]`, from `traversalview.cpp` and the reader
`engine-research/readers/2026-12-20-reader-live-section-clashes.md` section 2:
- In any move (vault, climb, squeeze, crawl) our `traversalview.cpp` made the body invisible (`TRAVERSAL_VIEW_HIDE_BODY`,
  b079, Tefa's ask was about the squeeze) and kept the VR arms.
- In a vault or climb only (Type 3/4) the pack's 200 ms timer counts the move as a cutscene: `handsWhenInGameState 3`
  hides OUR VR arms (ik.cpp, the bridge's `hidden`), and `on_cutscene_change(true)` shows James's arm bones
  (`hideArmsBones(false)`, upperarm_l_bn / upperarm_r_bn, `data/pawn_parameters.json`) and his neck bone.
- So a vault showed nothing at all: no body (ours), no VR arms (the pack's). b071-b078 had the body drawn and the VR arms
  hidden; Tefa on b078: *"the vaults are really good now!"* `[reported, Tefa, worn b078]`.

b131 (`traversalview.cpp`, `settings.h` `TRAVERSAL_VIEW_OWN_BODY_IN_VAULTS`, `TRAVERSAL_VIEW_JAMES_ARM_BONES`):
- Vault or climb: the body is NOT made invisible; James's upper-arm bones are un-hidden at the move's first look (20 ms,
  not the pack's 200-300 ms) and un-hidden again on any look where something hid them (the pack hides them the moment
  the move ends, while our view still glides back for 1 s); our VR arms hidden for the move and the glide back
  (`arms_hidden()`); when the VR arms come back James's arm bones are hidden again. The head stays invisible by
  material (`shadows.cpp`), the eyeballs by bone; unchanged.
- Squeeze and crawl: unchanged (body hidden, VR arms kept).
- `sh2vr_vaultbody_off.txt` in the profile (read each second) = the b130 way (Tefa's fallback, "completely turned off").
- Log lines: `traversalview: vault: James's own body stays drawn and his own arms are shown (read back hidden: left 0,
  right 0)`; `the VR arms are back: James's own arms hidden again (something hid them N time(s) ...)`.
- `[compile-verified 2026-12-20]`, no warnings in the file. Not run: no vault has been logged since b079 either (note
  2026-12-18e: that night's "vaults" were squeezes), so the first wear is also the first live check.
- Snapped as `vault body/v0.1.0-b131` in the builds repo; deploy backup `D:\SH2 builds\_backup-2026-12-20-2007-before-sh2vr-deploy`;
  deployed.sh re-stamped (6 files match).

## 2. SH2-086: menus and the flat UI stay put

Tefa: *"stay put"*. The installed `data/sh2_config.json` `uevr_ui_headLockedUI` set `false` with the game closed (backup
`D:\SH2 builds\_backup-2026-12-20-2008-sh2_config-before-headLockedUI-false`); the repo copy now matches the installed one
(also `fix_no_raytracing_visual_glitches` false, as installed). NOT WORN. `cutscreen.cpp` already undid the pack's head-follow
while the flat screen shows (~370), so cutscenes should look as before `[inferred-static]`.

## 3. Board

SH2-088 and SH2-086 got [VR USER] rows; SH2-075 (OFXR-Bridge) and SH2-049 (the frame-time A/B, an /lm job) put on hold,
the older SH2-062 fault row (F-350) on hold behind its newer row: 8 headset tests.
