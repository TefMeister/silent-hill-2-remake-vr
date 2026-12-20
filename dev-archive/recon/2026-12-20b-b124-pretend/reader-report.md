# 2026-12-20 /lm reader: the dim box (SH2-083), the arms-only shadow (SH2-084), the cutscreen.cpp split

From: the static reader of the 2026-12-20 /lm session (files only; nothing launched or attached; the game folder and the
UEVR profile not touched). For: the live session's owner, to fold into the notes and the dossier.

## A. SH2-083, the dim box coming out of a cutscene

What the files say `[inferred-static]`:
- Our camera fade is the camera manager's (`cutscreen.cpp` `camera_fade` 261-266, `manual_fade` 302-311). In UE it is
  applied inside the 3D picture's post pass, so the injector's menu layer (every UMG widget, drawn on its own flat quad,
  the size the main menu is shown at) is never darkened by it. A full-screen dark, part-see-through sheet in ANY widget
  therefore shows in VR as a floating "main menu sized" dark box that only becomes visible as our fade-in brightens the
  world behind it. In the flat game the same sheet just looks like an ordinary full-screen fade.
- No class dump of the game's widgets exists in the repo (the three `data/dev/sdk_*` files are weapon stubs). Known live:
  the widgets in the viewport at every load (lightfresh lines, e.g. `dev-archive/recon/2026-12-19l-b122-lastframe/run1/log-run.txt:218`):
  GameplaySaveMenu, GameplayFocus, GameplayHud, GameplayItemInvestigation, GameplayMenu, ReadingBase, CutceneSkip,
  ControlTips, SHDialogSubtitles, LoadingScreenWidget_BP.

Candidates, most likely first:
1. **The skip widget's fade sheet** `[hypothesis]`: `CutceneSkip_Widget_C` (in the viewport all through play) /
   `BaseSkipWidget_BP_C`, native `Class /Script/Cutscenes.CutsceneSkipWidget` (dossier section 35). The exe names
   `UCutsceneSkipWidget::OnSkipedFadeOutAnim` (hooked by us, `cutscreen.cpp:288`): the skip widget owns a fade-out
   animation, i.e. a full-screen black image whose opacity is animated. If the game also fades a natural end with it,
   that is exactly a dark sheet fading out while our fade-in runs. Live: objects of `Class /Script/Cutscenes.CutsceneSkipWidget`
   (the native parent lists the blueprint children's instances), `IsInViewport`, `GetVisibility`, `RenderOpacity`, then
   its tree (the pack's `widget.logWidgetDescendants(w)`, `libs/widget.lua:141`): an Image/Border named like
   Black/Fade/Background with alpha above 0 at the end.
2. **A sheet inside the HUD** `[hypothesis]`: `WidgetBlueprintGeneratedClass /Game/Game/UI/GameplayHUD/GameplayHud_Widget.GameplayHud_Widget_C`
   (or `/Game/Game/UI/GameplayFocus/GameplayFocus_Widget.GameplayFocus_Widget_C`): a transition / blend image. Same reads.
3. **The subtitles' background** `/Game/Game/Dialogs/UI/SHDialogSubtitlesWidget.SHDialogSubtitlesWidget_C`
   `[hypothesis, weaker]`: James's line was on screen at the end in Tefa's clip; but a subtitle band is low and narrow,
   not menu-sized.
4. **The pause / main menu widgets** `[unlikely]`: `InGameMenuWidget_BP_C` lingers after closing but answers
   `IsInViewport` false (KNOWN.md); `MainMenuWidget_BP_C` exists only at the main menu. "Main menu dim background" is
   most likely Tefa describing the look, not the class.
5. **Not a widget: the injector's own quad** `[hypothesis]`: right after `VR_2DScreenMode` goes off our thread puts
   `UI_FollowView/UI_Size/UI_Distance` back (`cutscreen.cpp:76-81`); a stale flat-screen frame on the quad would be dark.
   Telling sign: hiding every widget in the viewport does not remove it.

Cheapest live sequence (at BLACK NOW .. the fade-in, from the town-start street cutscene):
- list every `Class /Script/UMG.UserWidget` with `IsInViewport` true, plus `GetVisibility` and `RenderOpacity` (the
  lightfresh lister, `lightfresh.cpp:103-121`, is the pattern; it stops after 8 lists, so a new caller needs its own cap);
- the injector's picture (`uevr_screenshot`) with the box;
- on each candidate in turn: `SetVisibility(1)` (Collapsed, `settings.h:670`; what `crosshair.cpp:66` does) or
  `SetRenderOpacity(0.0)`, picture again; put it back with `SetVisibility(0)` / `SetRenderOpacity(1.0)`. Prefer hiding
  the sheet child, not the whole skip widget (the hold-to-skip prompt lives in it). Avoid `RemoveFromParent`
  (`crosshair.cpp:36` does it to the crosshair; the game may never add a skip widget back).

Where the code goes (cutscreen.cpp is full): a new small module, e.g. `uidim.cpp`: `uidim::tick(delta)` in
`plugin.cpp:121` after `cutscreen::tick` (find the widget by class once a second, as `crosshair::find`), and
`uidim::hide()` in `plugin.cpp:138` `on_post_engine_tick` beside `crosshair::hide()` (after the game's own tick, so a
widget the game re-shows is collapsed again before the frame is drawn; the visibility byte read from memory, not a call
a frame: `crosshair.cpp:44-69`). In VR our camera fade already does the transition, so the sheet can stay hidden.

Side finding for SH2-078 `[inferred-static]`: the pack also lifts camera fades. `libs/ui.lua:206-211` calls
`uevrUtils.stopFadeCamera()` (= `StopCameraFade`, `libs/uevr_utils.lua:3079-3091`) whenever its fade state leaves
"true", which happens when a widget with `fadeCameraWhenActive` 2 leaves the screen (`data/ui_parameters.json`:
LoadingScreenWidget_BP, GameplaySaveMenu, StartGameMenu, UserSelection) and on `GameplayEndGame_WidgetBP_C` going
(`main.lua:3645-3652`). b124's black set again every frame covers this either way; worth one log line if the end-dip
comes back.

## B. SH2-084, only the arms in the shadow under the first-enemy room's window light

How James is hidden and shadowed now `[inferred-static, the source]`:
- The visible body `CharacterMesh0`: head slots `MI_Invisible`, neck bone shown again, eyeballs hidden by bone, **its
  own shadow OFF in play** (`shadows.cpp:113-155`). The pack hides the body's arm bones in play
  (`main.lua:782-785` `pawnModule.hideArmsBones(not isInCutscene)`), and the head by `neck_02_bn` (`main.lua:764-772`,
  shown again by us every second, `shadows.cpp:143-145`).
- **The shadow body** (`shadows.cpp:164-200`): a second skeletal mesh following the body's pose, hidden in game,
  `CastShadow` on, `bCastHiddenShadow` on, **lighting channels 010 (channel 1 only) since b040**
  (`shadows.cpp:181`, `settings.h:731` `SHADOWS_COPY_ON_TORCH = false`). As a follower it shares the body's hidden
  arm bones (note 2026-11-06c section 2): its shadow is body + head, no arms.
- **The arms in the shadow are our IK arm mesh** (`ik.cpp:663-680`, a PoseableMeshComponent, visible, shadow left on,
  default channels = **channel 0 only**, as the 2026-11-06c table measured). The pack's forearm hands do not cast
  (`hands.cpp:91`).

Why one light shows arms only `[hypothesis, strong]`: in UE a light and a primitive interact only when their lighting
channels share a bit, for dynamic lighting AND dynamic shadow casting (baked shadows ignore channels). The window
light is most likely on channel 0 only (the engine's default for every light): it shadows the IK arms (channel 0) and
not the shadow body (channel 1 only). The armory lamp must have channel 1 as well (the game lights James with
channel-1 character lights, e.g. `SHcharacterLight_B_BP_C`); since the whole shadow there includes the arms, it is
probably 0 and 1. The dossier predicted it when b040 was planned (section 21: "a room light on channel 0 only would lose
the player's shadow"). Before b040 the copy was on 0 and 1 and would have shadowed under this window.
Ruled out by "the arms DO cast" (they would vanish too): the light's dynamic shadows off, a static light,
`bCastShadowsFromCinematicObjectsOnly`, `r.Shadow.CachedShadowsCastFromMovablePrimitives 0`. Not ruled out: a light
whose "shadow" there is screen-space (contact shadows / Lumen screen traces see only drawn things, so a hidden copy
never shows), and Virtual Shadow Maps treating hidden casters differently `[hypothesis, weak]`. Hidden BONES never
cast in any light (the vertices collapse); `bCastHiddenShadow` covers whole hidden components only.

Live reads, in order (UE 5.1 `[reported]`, dossier section 1):
1. The shadow body (the log names it: "the shadow body made on the pawn: ... (SkeletalMeshComponent ...)"):
   `LightingChannels` (byte: bit0 ch0, bit1 ch1, bit2 ch2; expect 0x02), `CastShadow`, `bCastDynamicShadow`,
   `bCastHiddenShadow`, `bHiddenInGame`, `bCastFarShadow`, `bCastContactShadow`.
2. The IK arm mesh (PoseableMeshComponent on the IK rig actor): `LightingChannels` (expect 0x01), `CastShadow`.
3. The window light: the light component behind James at the window (`Class /Script/Engine.LocalLightComponent` list as
   `shadowlamps.cpp:88-103`, plus `DirectionalLightComponent` and `RectLightComponent`): class, `Mobility`,
   `LightingChannels`, `CastShadows`, `CastDynamicShadows`, `CastStaticShadows`, `bCastShadowsFromCinematicObjectsOnly`,
   `ContactShadowLength`, `bUseRayTracedDistanceFieldShadows`, `bAffectsWorld`, `Intensity`.
4. The armory lamp: the same list.
5. Engine values: `r.Shadow.Virtual.Enable`, `r.ContactShadows`, `r.Shadow.CachedShadowsCastFromMovablePrimitives`.
6. The act (one call, reversible): `SetLightingChannels(true, true, false)` on the shadow body: floor picture under the
   window (the body should appear); back with `(false, true, false)`: picture (body gone). If it does NOT appear: the
   copy `SetHiddenInGame(false)` for one picture (hidden-ness is then the cause; the shadow-only way becomes a visible
   copy with `SetRenderInMainPass(false)` + `SetRenderInDepthPass(false)`, which still casts; `wiretest.cpp:126-133` has
   the calls).

Most likely fix: the shadow body back on channel 0 (`settings.h:731` true, or tied to the torch: channel 0 only while the
torch casts no shadows). b040 took it off because the head torch at the eyes threw hair shadows; since b052 the torch's
main light casts no shadows (`settings.h:68` `TORCH_SHADOWS_OFF`, `torch.cpp:217`). Check first: the torch's second
light (`g_lights[1]`, never given SetCastShadows(false)) and its fill lights (CloseLight is channel 0) cast no shadows,
and that `sh2vr_torch.txt` in the profile has no second number below 0.5 (that turns the main light's shadows back
on, `torch.cpp:79-93`); a channel-0 copy should follow that switch. Costs: James then
casts under every channel-0 shadow lamp (more than the flat game, where his body is channel 1 only); the armory is
held by the RHI thread (note 2026-12-10c): measure the frame there before/after.
Option the other way (consistent, no fix for Tefa's wish): IK arms on channel 1 only = no shadow at all under that
window, as in the flat game, and the torch no longer lights the hands.

## C. The cutscreen.cpp split (prepared in staging, NOT applied)

`~/github-backups/staging/silent-hill-2-remake-vr/2026-12-20-cutscreen-split/` (`split.py` + `native/`). The script
copies line ranges of the original byte for byte, asserts every one of the 794 lines lands exactly once, and drops only
the anonymous-namespace wrapper lines 27 and 86. **Built there: 0 errors, no warning in the cut files** (Release,
VS 2022, the same CMakeLists; `src/*.cpp` is globbed, so no build edit).

| file | lines | what (original lines) |
| --- | --- | --- |
| `cutscreen_internal.h` | 61 | the KEY_* constants (28-31), the Fade enum (251), extern declarations of what the files share |
| `cutscreen.cpp` | 394 | the flat-screen switch, its thread, watch(), the fade states, the sequence pause/resume, tell_over, tick (1-132 without 27/86, 246-273, 541-776) |
| `cutwatch.cpp` | 129 | camera at rest, cutscene players, time left, move/montage flags, the trace (133-245) |
| `cutevents.cpp` | 141 | the events table, the manual fade, the hooks and handlers (274-311, 453-540) |
| `cutfreeze.cpp` | 173 | the b122-b124 freeze and the held eye, `on_pre_view` (313-451, 777-792) |

Shared through the header: `g_flat, g_busy, g_said, dev_forced, in_cutscene, g_fade, fade_wanted` (cutscreen.cpp);
`g_settling, g_settle_s/still/first/travel, camera_at_rest, cutscene_playing, sequence_left, trace` (cutwatch);
`g_ev_start_black/freeze/end_black/now/stopped/goes_on, g_ev_player, g_ev_clock, manual_fade, manual_black,
hook_events` (cutevents); `g_fz_world_paused, g_fz_t, g_fz_start_ms, g_fz_unpause_retry, fz_say, lastframe_wanted,
view_to, world_pause, freeze_begin, freeze_hold, freeze_end` (cutfreeze). To apply: tag `pre-split-2026-12-20` on the
repo, run `python -I split.py dev-archive/native/src` (it checks the original is 794 lines), build, then the next
behaviour change goes in the right file. The DLL's bytes will differ from b124's (code layout), so the proof of no
change is the same log lines on the next run, not the hash.
