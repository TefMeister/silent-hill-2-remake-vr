// reflprobe.h -- WHAT THE LUMEN REFLECTIONS' BLEND STEP IS HANDED FOR EACH EYE (2026-12-18, b099, row SH2-045).
// A MEASURING SWITCH, OFF BY DEFAULT: with no switch file not one byte of the game is touched.
//
// The double picture and the coloured mess in the right eye live in the Lumen reflections and vanish at an inner
// picture of 100 % (modding-notes/2026-12-18d). The step that blends this frame's reflections with the stored ones of
// the frame before is the engine's UpdateHistoryReflections, exe + 0x350C3D0 (found by the texture name
// "Lumen.Reflections.NumHistoryFramesAccumulated"; read 2026-12-18, modding-notes/2026-12-18e-...b100...). In this game it is
// the stock Unreal 5.1 code: it bounds the history with the rectangle the SAME eye record was drawn with the frame
// before (eye record + 0x12F0, written at the step's own end from the view's rectangle at view + 0x2478), and nothing
// else in the renderer writes that rectangle. So the code is right and the question is what it is FED at run time.
// That cannot be read at the desk; this module reads it in the running game.
//
// How: the step has exactly ONE caller (exe + 0x3505B95, a plain 5-byte call). The call's target is pointed at a
// 44-byte stub of ours that saves the four register arguments, calls observe() below, restores them and jumps to
// the real step. observe() runs on the render thread just BEFORE the step reads its inputs.
//
// Switch file sh2vr_reflprobe.txt in the profile, one number, looked for every 2 s:
//   no file or 0   nothing (the call put back if we had changed it)
//   1              measure: one log line per eye record every 2 s (and at once when something changes)
//   2              measure AND correct (a TEST): where the stored rectangle or its four scale numbers are not the
//                  ones this eye record drew with the frame before, they are written back just before the step
//                  reads them. Which step runs last: ours, at the read itself (the engine's own write was at the
//                  END of the frame before). The line counts every correction and shows before and after.
// The call is changed only when its 5 bytes and the step's first 16 bytes are the ones this was found in (another
// game version: one log line, nothing touched), in one 32-bit store.
#pragma once

namespace sh2vr::reflprobe {

void tick(float delta);   // game thread

} // namespace sh2vr::reflprobe
