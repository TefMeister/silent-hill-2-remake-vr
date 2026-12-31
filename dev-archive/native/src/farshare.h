// farshare.h -- A TEST SWITCH (2026-12-31, row SH2-091): ONE FAR-LIGHT STORE FOR BOTH EYES. OFF unless asked: with no switch file
// not one byte of the game is touched.
//
// What was read (note 2026-12-31, the exe, no game): an eye's far-light store (Lumen's radiance cache) is 0x80 bytes INSIDE that
// eye's record, at + 0x1348; a second one of the same kind (the see-through things' own) at + 0x13C8. Nothing points at them: the
// bounce light (exe + 0x35A0D65 / + 0x35A0E51) and the see-through lighting (exe + 0x358A16B) each add the number to the record's
// address and put the result in a LIST handed to the one update routine (exe + 0x350E0A0). So the list is the handle.
//   - The update gives its new pictures and lists back to the store AT ONCE, while the frame is still being set up
//     (exe + 0x3514E80 .. 0x3515029), so a second update of the same store in the same frame goes on from where the first stopped.
//   - The store's grids are placed around the eye in one small routine (exe + 0x350DD20: the eye's position from view + 0xA68, snapped
//     to whole cells). Two eyes 6.4 cm apart snap alike nearly always; where they do not, the grid would hop to and fro in one frame.
//   - Each entry of the store is stamped with the eye record's OWN frame count (record + 0x5E8), not the game's.
//
// What: (1) at the update's three calls the list is gone through first, and every store of the RIGHT eye's record becomes the same
// store of the LEFT eye's record: both eyes mark what they need in one store, a far-light value is traced once and read by both.
// (2) at the one call that places the grids: a store already placed in this frame keeps its grids (the engine's own habit for the
// blocking map, lightshare.h). (3) Only while both eye records are there and are the kind this was written for; their frame counts, which a frame with one eye alone leaves
// one apart for good, are brought together before each shared update (the right one is set to the left one's; b223 run, 2026-12-31).
//
// Which step runs last: the engine's update, on the store we name. With the far-light budget at 0 (our setting since b210) a value
// is traced once and kept: both eyes then read the same number, which is the cure looked for (the corner pane 65 / 77).
// NOT known, to look at in the first run: whether the left eye's store has room for what both eyes need (it is sized for one), and
// the last cells at each grid's edge. The right eye's own store sits unused meanwhile and is refreshed on the way back.
//
// ASK: `sh2vr_farshare.txt` in the profile: 1 = the main store, 2 = also the see-through things' store; 0 or no file = off (live).
// The log's own proof, every 10 s while on: how many lists were changed, how many grids were kept, both records' frame counts.
#pragma once

namespace sh2vr::farshare {

void tick(float delta);   // the game thread

} // namespace sh2vr::farshare
