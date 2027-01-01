// settings_wirepaint.h -- the numbers of the painted power-line reflections (wirepaint.cpp, gpustate.cpp; row SH2-065,
// note modding-notes/2026-12-22). Included at the end of settings.h. Addresses are for the one game version the rest
// of the reflections work was found in (reflwipe checks the bytes before anything is touched).
#pragma once

namespace sh2vr::settings {

// ---- the exe: where things are (RVAs) ----
constexpr unsigned WIREPAINT_COPY_PASS_RVA = 0x402AB80;       // the engine's AddCopyTexturePass(builder, from, to, info); names its pass "CopyTexture(%s -> %s)" at exe + 0x402AC48
constexpr unsigned WIREPAINT_PASS_FLAG_RVA = 0x402ACDB;       // in that copy step: 41 B1 08 = mov r9b, 8, the pass flags (8 = copy; 0x10 more = never dropped as unused)
constexpr unsigned char WIREPAINT_PASS_FLAG_GAME = 0x08, WIREPAINT_PASS_FLAG_KEPT = 0x18;
constexpr unsigned WIREPAINT_RAY_CALL_RVA = 0x35049FC;        // the call that makes "Lumen.Reflections.ReflectionRayBuffer" (four half floats), in the reflections function exe + 0x3504590
constexpr unsigned WIREPAINT_DEPTH_CALL_RVA = 0x3504A98;      // the call that makes "Lumen.Reflections.ReflectionDownsampledDepth" (one float)
constexpr unsigned WIREPAINT_NAME_RAY_RVA = 0x697A4F0;        // the pictures' name texts: the stand-in tells the making calls apart by the name it is handed
constexpr unsigned WIREPAINT_NAME_DEPTH_RVA = 0x697A540;
constexpr unsigned WIREPAINT_NAME_RADIANCE_RVA = 0x697A630;
constexpr unsigned WIREPAINT_NAME_HIT_RVA = 0x697A690;
constexpr unsigned WIREPAINT_NAME_RESOLVED_RVA = 0x697A6E0;
constexpr unsigned WIREPAINT_VIEW_RECT = 0x2478;              // the view (r13 in the reflections function): min x, min y, max x, max y (read at exe + 0x3504877)
constexpr unsigned WIREPAINT_FRAME_FACTOR = 0xF0;             // the reflections function's own frame (rbp): the downsample factor (exe + 0x350489D)
constexpr unsigned WIREPAINT_FRAME_VIEW_SIZE = 0xF8;          // ... the view's size / factor, two whole numbers (exe + 0x350492D)
constexpr unsigned WIREPAINT_FRAME_BUFFER_SIZE = 0x100;       // ... the buffer's size / factor (exe + 0x350493A)
constexpr size_t WIREPAINT_DESC_BYTES = 0x38;                 // a picture description (flags 0, clear value 8, size 0x20, format byte 0x2E, GPU mask 0x30)
constexpr size_t WIREPAINT_DESC_EXTENT = 0x20;
constexpr size_t WIREPAINT_INFO_BYTES = 0x3C;                 // the copy step's info: size 0, from-position 0xC, to-position 0x18, slices 0x2C = 1, mips 0x38 = 1
constexpr size_t WIREPAINT_INFO_FROM_X = 0x0C, WIREPAINT_INFO_SLICES = 0x2C, WIREPAINT_INFO_MIPS = 0x38;
constexpr unsigned WIREPAINT_VIEW_SCAN_FROM = 0x40, WIREPAINT_VIEW_SCAN_TO = 0x1400;   // where in the view its matrices are looked for (by their shape)

// ---- the markers: tiny pictures whose odd size tells our copies from the game's ----
constexpr unsigned WIREPAINT_MARK_W = 37;                     // every marker's width; the copy's from-x (0..36) carries the slot number
constexpr unsigned WIREPAINT_MARK_H0 = 19, WIREPAINT_MARK_H_STEP = 2;   // heights 19, 21, 23, 25 = ray, depth, hit, radiance
constexpr int WIREPAINT_SLOTS = 32;                           // view records in flight (two eyes, front layer, water: a handful a frame)

// ---- the wires ----
constexpr int WIREPAINT_MAX_SPANS = 160;                      // spans handed to the GPU at most (the nearest)
constexpr int WIREPAINT_SPAN_SETS = 4;                        // span buffers in rotation (the game thread fills the next, the frame in flight keeps its own)
constexpr double WIREPAINT_RANGE_CM = 8000.0;                 // spans within this of James ("range N" in the file, metres)
constexpr float WIREPAINT_RADIUS_CM = 1.2f;                   // a wire's radius ("radius N", cm)
constexpr float WIREPAINT_DARK = 0.9f;                        // how dark a fully covered ray gets ("dark N", 0..1)
constexpr float WIREPAINT_FOG_CM = 6000.0f;                   // the wire fades with its distance from the road point over this ("fog N", metres)
constexpr float WIREPAINT_SHARP = 1.0f;                        // how far a ray near a level mirror's direction is pulled onto it ("sharp N", 0..1; 0 = the engine's own ray)
constexpr float WIREPAINT_SHARP_WITHIN_DEG = 35.0f;           // ... and how near it must lie for that ("within N", degrees): the road and puddles, not walls
constexpr float WIREPAINT_CULL_S = 0.5f;                      // the near spans are picked again this often
constexpr double WIREPAINT_PAWN_TO_GROUND_CM = 90.0;          // the pawn's place is his middle: 107 where his feet read 17 (note 2026-12-22, section 6)
constexpr double WIREPAINT_EYE_CM = 170.0;                    // his eyes over the ground: which puddle shows which wire (wireplace.h)
constexpr float WIREPAINT_SCAN_S = 3.0f;                      // the loaded cables are looked for this often
constexpr double WIREPAINT_SCAN_SLICE_MS = 0.25;               // ... a scan does at most this much in one frame (SH2-227: it took 5 to 6 ms in one go)
constexpr float WIREPAINT_SCAN_IDLE_S = 60.0f;                 // ... but only this often while no part of the world has loaded or left lately
constexpr float WIREPAINT_SCAN_BUSY_S = 12.0f;                 // "lately": this long after the count of loaded parts changed
constexpr float WIREPAINT_SCAN_AFTER_LOAD_S = 0.5f;            // the first scan this soon after such a change
constexpr float WIREPAINT_LEVELS_S = 0.5f;                     // the count of loaded parts is read this often
constexpr float WIREPAINT_FILE_S = 1.0f;                      // the switch file is read this often
constexpr float WIREPAINT_SAY_S = 20.0f;                      // a count line at most this often while on
constexpr double WIREPAINT_TEST_WIRE_UP_CM = 400.0, WIREPAINT_TEST_WIRE_LEN_CM = 8000.0, WIREPAINT_TEST_WIRE_SAG_CM = 40.0;   // test view 4: one wire over James
constexpr float WIREPAINT_TEST_WIRE_RADIUS_CM = 6.0f;
constexpr double WIREPAINT_CAMERA_NEAR_PAWN_CM = 10000.0;     // the matrix taken for "eye to world" must put the eye this near James
constexpr int WIREPAINT_AFTER = 1, WIREPAINT_PART = 1, WIREPAINT_RUNS = 1;   // b208: the second pass beside the first (the lines in a puddle's mirror core), the view's part only, the half-size run only: worn and kept by Tefa 2026-12-28

// ---- b154 (2026-12-22, SH2-065): the SECOND painting pass, after the engine's smoothing; the cost keys ----
// The reflections function's filter branch ends with the call at exe + 0x3505F0B (to exe + 0x4006000, rcx = the frame
// builder in r14): by then the resolve, the time blend and the smoothing filter passes are all added, and
// [rbp - 0x48] is the picture the function hands back (0x143505F10). The time blend keeps ITS OWN output as next
// frame's history (not this picture), so darkening here does not pile up from frame to frame.
constexpr unsigned WIREPAINT_AFTER_CALL_RVA = 0x3505F0B;
constexpr unsigned WIREPAINT_AFTER_TARGET_RVA = 0x4006000;
constexpr int WIREPAINT_FRAME_FINAL = -0x48;                  // the reflections function's frame: the picture handed back
constexpr unsigned WIREPAINT_MARK_FINAL_H = 27;               // the fifth marker's height (19 + 2 x 4): the handed-back picture
constexpr size_t WIREPAINT_STUB_SPARE = 64;                   // our second stand-in sits this far into reflwipe's stub page

constexpr float DEVTURN_LOOK_S = 0.5f;                        // devturn.cpp: how often sh2vr_turn.txt is looked for

} // namespace sh2vr::settings
