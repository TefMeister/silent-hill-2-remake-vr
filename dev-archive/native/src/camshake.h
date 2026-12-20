// camshake.h -- no camera shake in VR (the standing rule: every screen effect off in VR, screen shake included) [ID SH2-067]
// (b126, 2026-12-20).
//
// The pack's main.lua has Praydog's two shake hooks (LegacyCameraShake's BlueprintUpdateCameraShake and ReceivePlayShake,
// forced native, ShakeScale 0), but they sit in its last section, which has NEVER RUN here: the script stops at
// `reticule.registerCustomTargetCallback` (F-479, note 2026-12-18b section 1 [verified-live 2026-12-18]). So shakes
// play today. Making that section run would switch on ten other things at once (note 2026-12-18c section 2, ray
// tracing ON among them), so this takes only the shake part, our own way: no hooks, no Blueprint function forced
// native (a forced-native BP function called while its owner is half-built fits an old crash, dossier 3 [hypothesis]).
//
// The lever: the camera manager's shake modifier (CameraModifier_CameraShake), which plays EVERY shake, legacy and
// pattern alike. Disabled, the camera manager skips it when it builds the view [reported: Unreal 5's
// APlayerCameraManager::ApplyCameraModifiers skips a modifier whose IsDisabled() is true; not read in this exe].
// Which step runs last: the view is built in the camera manager's update (the game's tick); UEVR's stereo offsets are
// added after it to that view, so a shake left out there never reaches either eye. We act before the next update.
// Proof: IsDisabled() read before and after, logged once per modifier; the next run's log says whether it held.
// VR only: with the headset off the modifier is enabled again. sh2vr_camshake_keep.txt in the profile = leave it alone.
#pragma once

namespace sh2vr::camshake {

void tick(float delta);   // pre-engine tick: once a second, the shake modifiers off while the headset is up

} // namespace sh2vr::camshake
