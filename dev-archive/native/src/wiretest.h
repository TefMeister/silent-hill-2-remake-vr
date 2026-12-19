// wiretest.h -- THE POWER-LINE STAND-IN'S FIRST TRY (row SH2-065; b119, 2026-12-19, /pd, nothing run).
// Tefa 2026-12-19, b118 worn: "they are still the blocky reflections all the way with no power lines showing"; his rule:
// "otjerwise we HAVE to figure out a way to make power lines visible with the blocky reflections". The design
// (modding-notes/2026-12-18c, section 3): fat cylinders along each wire that only the reflection traces. Its first
// try, before any wire table: ONE visible cylinder 8 m up over the hydrant puddle. Is it in the dull reflection at all?
//
// A file sh2vr_wiretest.txt in the profile puts it there, placed from where James stands and where the view looks at
// the moment the file appears or changes (looked for once a second); the file gone = the piece gone. One line, all
// optional, in this order:
//     thickness_cm  forward_m  up_m  length_m  [hidden]
// (empty file = 30 6 8 20). "hidden" = not drawn for the eyes (bRenderInMainPass off): the reflection's own test, try 3
// of the design. While a piece stands, r.Lumen.TraceMeshSDFs.TraceDistance is 3000 (the design's one setting; 2026-12-18b:
// no cost measurable at one spot); the game's value comes back when the file goes.
// The engine's own 100 cm cylinder (or its cube when no cylinder is loaded), lying across the view, no collision, no shadow.
#pragma once

namespace sh2vr::wiretest {

void tick(float delta);   // game thread; dev only: no file, nothing

} // namespace sh2vr::wiretest
