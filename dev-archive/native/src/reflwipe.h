// reflwipe.h -- A CURE TO TRY (2026-12-19, b113, row SH2-045): THE LUMEN REFLECTIONS' TWO UNWIPED PICTURES ARE WIPED
// AT THEIR MAKING. OFF unless asked: with no switch file not one byte of the game is touched.
//
// Why: in the engine's Lumen reflections function (exe + 0x3504590) four pictures are made for each eye:
//   "Lumen.Reflections.ResolvedSpecularIndirect" and "...ResolveVariance"       made at exe + 0x350553A / + 0x35055BD, NEVER wiped,
//   "Lumen.Reflections.SpecularIndirect" and "...AccumulatedResolveVariance"    made at exe + 0x3505B03 / + 0x3505B2B, wiped at once
//                                                                               (exe + 0x3505B44 / + 0x3505B56, the engine's
//                                                                               own wipe, exe + 0x40290C0, with all noughts).
// The first pair is filled only tile by tile (the resolve step and the smoothing step both run over the list of
// reflecting tiles), so everything outside those tiles keeps whatever lay in that memory before. And WITH the smoothing
// (bilateral) filter on, the function hands back the first, unwiped picture (the filter writes its result into it,
// exe + 0x3505C35 and + 0x3505F10); with the filter off it hands back the wiped one (exe + 0x3505B28). That is exactly
// the live finding of 2026-12-19 (note 19f): filter off = the noise gone. The front-layer and water forms of the same
// function skip the time blend and hand back the unwiped picture always (exe + 0x3505AE1).
//
// What: the two making calls are pointed at a stand-in of ours that does what the engine does for the second pair:
// marks the description "can be drawn to" (the same bit the engine itself sets on the same description a little later,
// exe + 0x3505AE7 and + 0x3505B08), makes the picture, and adds the engine's own wipe for it. Order: the wipe is added
// right after the making, so it runs BEFORE the resolve step fills the tiles.
//
// Which step runs last: the engine's resolve and smoothing steps, over our wipe. We only decide what the untouched
// parts hold (nought = no reflection), never what the engine writes.
//
// ASK: `sh2vr_reflwipe.txt` in the profile = on. Taken away = the two calls are put back as they were (a live A/B/A).
// Only when the bytes at both spots are the ones this was found in (another game version: nothing is touched).
#pragma once

namespace sh2vr::reflwipe {

void tick(float delta);   // the game thread

} // namespace sh2vr::reflwipe
