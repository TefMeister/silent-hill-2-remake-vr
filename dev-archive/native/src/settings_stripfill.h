// settings_stripfill.h -- the numbers of the strip fill (stripfill.cpp; row SH2-082, note modding-notes/2027-01-02c).
// Included at the end of settings.h. Addresses are for the one game version the fog and light-grid functions were read
// in (2027-01-02, no game running); stripfill checks the bytes before anything is touched.
#pragma once

namespace sh2vr::settings {

// ---- the exe: the fog function (exe + 0x39709D0, once per eye; r12 = the frame builder at our spot, rbp = its frame) ----
// Its order, read in the exe: the light picture is made (+ 0x3971A45), the lighting pass "LightScattering %dx%dx%d" is
// handed over (+ 0x39726E1), THEN the picture object of "VolumetricFog.IntegratedLightScattering" is built (+ 0x39727BF),
// and only after that the "FinalIntegration" pass (+ 0x3972B45) reads the light picture. The light picture is also what
// the fog keeps as next frame's memory. So copies added at + 0x39727BF run after the lighting and before both readers.
constexpr unsigned STRIPFILL_FOG_CALL_RVA = 0x39727BF;       // call exe + 0x1069160 (a picture object built in place: this, name, description, flags)
constexpr unsigned STRIPFILL_FOG_TARGET_RVA = 0x1069160;
constexpr unsigned char STRIPFILL_FOG_BEFORE[7] = {0x48, 0x8D, 0x15, 0xB1, 0x2D, 0x0F, 0x03};   // lea rdx, [L"VolumetricFog.IntegratedLightScattering"]
constexpr int STRIPFILL_FOG_FRAME_PICTURE = 0x710;           // [rbp + 0x710]: the light picture (written at + 0x3971A72, read back at + 0x39729AF)
constexpr int STRIPFILL_FOG_FRAME_VIEW = 0x58;               // [rbp + 0x58]: this eye's view (written at + 0x3970B49)
constexpr int STRIPFILL_FOG_FRAME_BUILDER = -0x98;           // [rbp - 0x98] = [rsp + 0x68]: the frame builder (r12 is loaded from it at + 0x39726C9)

// ---- the exe: the mist light grid's function (exe + 0x3589F70; r15 = the frame builder, r14 = the view, rbp = its frame) ----
// Its last pass "Integrate %ux%ux%u" writes the grid and the time-blended grid; it is handed over at + 0x358B9B6. The two
// time-blended pictures ("Lumen.TranslucencyVolume.SHLightingNewHistory0", made at + 0x358B0B3 and + 0x358B0D4) are kept
// as next frame's memory right after. In the frame's picture list the grid comes BEFORE the fog (362 against 938).
constexpr unsigned STRIPFILL_GRID_CALL_RVA = 0x358B9B6;      // call exe + 0x4006000 (rcx = the builder, rdx = the pass)
constexpr unsigned STRIPFILL_GRID_TARGET_RVA = 0x4006000;
constexpr unsigned char STRIPFILL_GRID_BEFORE[4] = {0x66, 0x89, 0x47, 0x2A};   // mov word ptr [rdi + 0x2A], ax
constexpr int STRIPFILL_GRID_FRAME_PICTURE0 = -0x98;         // [rbp - 0x98] = [rsp + 0x68]: the first time-blended picture (+ 0x358B0BB)
constexpr int STRIPFILL_GRID_FRAME_PICTURE1 = -0xA0;         // [rbp - 0xA0] = [rsp + 0x60]: the second (+ 0x358B0EA)

// ---- a picture object and its description (the object keeps a copy of the 0x38 bytes it was made from) ----
constexpr unsigned STRIPFILL_PICTURE_DESC = 0x38;            // the description inside the picture object (exe + 0x10691B9 on)
constexpr size_t STRIPFILL_DESC_BYTES = 0x38;
constexpr size_t STRIPFILL_DESC_EXTENT = 0x20;               // two whole numbers: width, height
constexpr size_t STRIPFILL_DESC_DEPTH = 0x28;                // 16 bits: the depth of a 3D picture
constexpr size_t STRIPFILL_DESC_KIND = 0x2D;                 // the top three bits say what kind of picture
constexpr unsigned char STRIPFILL_DESC_KIND_3D = 2;          // ... 2 = a 3D one (the light grid's description reads 0x41, sh2vr_rdglist.tsv)

// ---- the view: its matrices (4 x 4 of doubles) ----
constexpr unsigned STRIPFILL_VIEW_EYE_TO_WORLD = 0x550;      // wirepaint's log, 51 of 51 finds: "eye-to-world at view + 0x550"
constexpr unsigned STRIPFILL_VIEW_WORLD_TO_EYE = 0x4D0;      // its neighbour, the same turn turned back (checked by shape at every use)
constexpr unsigned STRIPFILL_VIEW_SCAN_FROM = 0x40, STRIPFILL_VIEW_SCAN_TO = 0x1400;   // the projection is the first projection-shaped matrix in here, as in wirepaint
constexpr unsigned long long STRIPFILL_SCAN_MS = 250;        // how often the projection is looked for while not found

// ---- the markers: tiny 3D pictures whose odd size tells our copies from the game's (wirepaint's are 2D and 37 wide) ----
constexpr unsigned STRIPFILL_MARK_W = 41;                    // the copy's x in the marker (0..40) carries the slot number
constexpr unsigned STRIPFILL_MARK_H0 = 19, STRIPFILL_MARK_H_STEP = 2;   // heights 19, 21, 23 = the fog's light picture, the grid's first, its second
constexpr size_t STRIPFILL_INFO_TO_X = 0x18;                 // the copy step's info: the to-position (wirepaint's settings name the rest)
constexpr int STRIPFILL_SLOTS = 32;                          // fills in flight (two eyes x three pictures a frame)

// ---- the fill ----
constexpr int STRIPFILL_PAD = 1;                             // a strip is widened by this many cells ("pad N")
constexpr float STRIPFILL_MAX_SHARE = 0.34f;                 // a strip wider than this share of the picture is a cut: nothing filled ("max N")
constexpr unsigned long long STRIPFILL_STALE_MS = 250;       // last frame's view older than this is not "last frame" (a pause, a load)
constexpr int STRIPFILL_TEST_SHARE = 8;                      // test views: a strip of a 1/8 of the width at the right edge
constexpr int STRIPFILL_TEST_EVERY = 64;                     // test 2: in one call out of this many
constexpr int STRIPFILL_SEATS = 8;                           // our own pictures, one pair per size of engine picture
constexpr unsigned long long STRIPFILL_SEAT_IDLE_MS = 10000; // a pair not used for this long may make room for a new size
constexpr float STRIPFILL_FILE_S = 0.5f;                     // the switch file is looked at this often
constexpr float STRIPFILL_SAY_S = 20.0f;                     // a count line at most this often while on
constexpr int STRIPFILL_MAX_SAID = 400;                      // count lines in a run

} // namespace sh2vr::settings
