// bouncewipe.h -- A TEST SWITCH (2026-12-31, row SH2-082): THE BOUNCE LIGHT'S PICTURES ARE WIPED AT THEIR MAKING.
// OFF unless asked: with no switch file not one byte of the game is touched.
//
// Why (note 2026-12-31, the exe read with no game running): the bounce light (Lumen's screen probe gather, exe + 0x359EC40 and the
// functions it calls) makes about thirty pictures for each eye and frame, and the engine wipes NONE of them at their making (only the
// adaptive probes' header and some lists). Each is sized for the whole two-eye picture, and one eye fills only its own part: its own
// rectangle of the full-size ones, the first columns and the placed rows of the probe sheets. Everything else keeps whatever lay in
// that memory before. The reading found no step that MUST read those leftovers (the look into the past is clamped to the eye's own
// rectangle in both places it happens), but the shaders themselves cannot be read from the program file, so it could not be ruled out.
// The reflections had exactly this (reflwipe.h, SH2-045), and there the wipe cured it before the reader was known.
// What Tefa sees that would fit: white dots for a moment on beams, shelf edges and the edges of the gap (where the adaptive probes
// sit), and wrong first light on wall that has just come into view.
//
// What: each making call (bouncewipe_sites.h, made from the program file by sites.py) is pointed at a stand-in of ours that makes the
// picture exactly as the game asked and then adds the engine's own wipe for it, through a write handle, the way the engine wipes its
// adaptive probes' header: its float wipe (exe + 0x4029F70) or its whole-number wipe (exe + 0x4029F90), by the picture's number
// format; a format this was not written for is left alone and named once. Nothing in a description is changed.
//
// Which step runs last: the engine's own filling steps, over our wipe. We only decide what the parts nobody fills hold (nought).
//
// ASK: `sh2vr_bouncewipe.txt` in the profile with a number: 1 = the nine full-size pictures, 2 = also the fifteen probe sheets,
// 3 = also the six trace-side pictures; 0 or no file = off, every call put back as it was (a live A/B/A, no restart).
// The log's own proof: one line for each picture the first time it is made while on (name, size, format, which wipe), and a count
// line now and then. Only when every call's bytes are the ones this was found in (another game version: nothing is touched).
//
// THE FINER STORE (b266, 2027-01-01, SH2-082's uncover glow), in the same stand-in: `sh2vr_finestore.txt` with "<main> <side>"
// (0 / 16 / 32) makes DiffuseIndirect and/or the backface and rough-specular pictures in a finer number format than the game asks,
// in the main function and in the time blend alike, so a picture and next frame's memory of it (which IS that picture, handed on) agree.
// Nothing copies these pictures; every reader samples them, so the format is free (read in the exe, note 2027-01-01j).
// Which step runs last: the engine's own making function, with our format byte; the byte in the game's description is put back at once.
// It proves itself in the log (one "finestore:" line a picture: what the game asked, what was made) and by rawlevel.py: the settled
// picture no darker than a raw one at memory 64. b266: OFF unless asked. b267: the two side pictures in half floats with no file
// (settings: FINESTORE_MAIN / _SIDE; proven 2027-01-01, note 2027-01-01j); a file with 0 = as the game asks. Live A/B/A with no restart.
#pragma once

namespace sh2vr::bouncewipe {

void tick(float delta);   // the game thread

} // namespace sh2vr::bouncewipe
