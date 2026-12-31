// lightshare.h -- BOTH EYES READ ONE BLOCKING MAP (b063, 2026-12-09, row SH2-035; Tefa 2026-12-06: "one store shared
// by both eyes"; 2026-12-05: the eye fix "must be instant, otherwise it's no use just normally playing").
// Read from the game's program file on disk (modding-notes/2026-12-09, dev-archive/recon/2026-12-09-shared-light-store/):
//   - each eye's scene record (FSceneViewState) does not hold its blocking map (the global distance field) itself; it
//     holds a counted POINTER to it, at record + 0x25A0 (the record's constructor at 0x1437D0440 either makes a new
//     one, 0x2D8 bytes, or, given another record to share with, takes that record's pointer and counts it up);
//   - the per-view update (0x143384D28) starts by asking that object "were you already updated in this frame?"
//     (its frame number at +0x30 against the view family's) and, if so, updates nothing and just uses it.
// So the engine already knows how two views share one map and bring it up to date once a frame (Epic built it for
// the six faces of a cube capture). The injector's two eyes are simply never told to. This file tells them: the right
// eye's record gets the left eye's pointer. One 8-byte write; the right eye's own map is kept alive and put back when
// the switch goes off. With one map there is nothing for the eyes to disagree about, at any moment.
// NOT covered: the far-light store (Lumen's radiance cache) sits inside each record, not behind a pointer; lightfresh
// still refreshes it after loads and jumps. Whether it still drifts once both eyes trace against one map is the
// first thing to measure.
// OFF in the build until it is proven on the pretend headset: sh2vr_lightshare.txt in the profile, one number,
// read every second: 1 = share, 0 = each eye its own (put back live). Every step is a `lightshare:` log line.
#pragma once

namespace sh2vr::lightshare {

void tick(float delta);   // the game thread, every frame
bool shared();            // both eyes read one blocking map right now (lightfresh then refreshes the store only)
bool eye_floats(unsigned offset, float& left, float& right);   // one number from each eye's scene record, read only (placelog's exposure); false when there are not two records

} // namespace sh2vr::lightshare
