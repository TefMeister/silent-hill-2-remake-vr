// wirestandin.h -- THE POWER LINES IN THE PUDDLES (row SH2-065; b138, 2026-12-21, /pd, Opus).
// Tefa 2026-12-21: "7 yes" (build the hidden power-line bars along every line). The design: modding-notes/2026-12-18c
// section 3; proven at one spot 2026-12-19 (note 2026-12-19k section 4): a 30 cm bar hidden from the eyes (main AND
// depth pass off) still shows as a streak in the puddle's Lumen reflection. The game's real wires are 2-5 cm: too thin
// for the rough copy of the town that reflection traces.
//
// What it does: the game's power lines are merged static meshes (MERGED_CableConnect_*_Static, one per stretch of
// town). The table sh2vr_wiretable.txt in the profile (made on this PC by dev-archive/tools/wiremesh: wiremesh.exe
// reads the user's own game files, wirefit.py fits each wire's centre line) lists every wire as straight pieces in its
// mesh's own space. Every few seconds the loaded cable meshes are found; for each piece within RANGE of James a
// plain cylinder THICK cm across is laid along it, owned by the cable's own actor (it goes when the level piece goes),
// drawn for no eye (main and depth pass off), no shadow, no collision, in the distance-field scene. While any stands,
// r.Lumen.TraceMeshSDFs.TraceDistance is 3000 (the 2026-12-18 try: no cost measurable at one spot).
//
// Switches: a "show" line in the table = the bars drawn for the eyes too (to check they sit on the real wires).
// no table = nothing (the table is made per PC, from the user's own files). sh2vr_nowires.txt in the profile
// = off at once (the pieces removed); taking it away puts them back. The table's "thick N" line sets the thickness, "range N" how far from James (metres), "far_thick N" (cm) the thickness at that edge, "fade_from N" (m) where the thinning starts; "merge_per_m N" + "merge_from N": far bunches thinned to one wire (pieces carry their gap).
#pragma once

namespace sh2vr::wirestandin {

void tick(float delta);   // game thread

} // namespace sh2vr::wirestandin
