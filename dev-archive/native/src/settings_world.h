// settings_world.h -- the named numbers of volumeguard.cpp, loadscreen.cpp, loadblack.cpp and hitchlog.cpp (b196, 2026-12-25); part of
// sh2vr::settings, in its own file because settings.h is over its size (included at its end).
#pragma once

#include <cstddef>
#include <cstdint>

namespace sh2vr::settings {

// ---- the crash at exe + 0x2AE8984 (volumeguard.cpp, SH2-079 / F-487) ----
constexpr bool VOLUMEGUARD_ON = true;
constexpr const wchar_t* VOLUMEGUARD_OFF_FILE = L"sh2vr_novolumeguard.txt";   // present at the start = not installed
constexpr unsigned VOLUMEGUARD_CALL_RVA = 0x2AD1F1D;     // the call's E8 byte, in the function exe + 0x2AD1E80
constexpr unsigned VOLUMEGUARD_REAL_RVA = 0x2AE8970;     // what it calls: the first volume of the manager's list that holds the point
constexpr uint8_t VOLUMEGUARD_FLAG_OFFSET = 0x61;        // the asking object's last answer (one byte), compared right after the call
constexpr size_t VOLUMEGUARD_BEFORE = 8;                 // bytes of the pattern in front of the call
constexpr uint8_t VOLUMEGUARD_AROUND[] = {               // read from the exe 2026-12-25, exe + 0x2AD1F15 on
    0x48, 0x8D, 0x54, 0x24, 0x38,                        // lea  rdx, [rsp + 0x38]
    0x48, 0x8B, 0xC8,                                    // mov  rcx, rax
    0xE8, 0x4E, 0x6A, 0x01, 0x00,                        // call exe + 0x2AE8970 (the four bytes behind E8 are ours to change: not compared)
    0x48, 0x85, 0xC0,                                    // test rax, rax
    0x0F, 0x95, 0xC2,                                    // setne dl
    0x88, 0x53, 0x60,                                    // mov  [rbx + 0x60], dl
    0x3A, 0x53, 0x61,                                    // cmp  dl, [rbx + 0x61]
};
constexpr unsigned long long VOLUMEGUARD_SAY_AGAIN_MS = 30000;   // the count is said at once the first time, then at most this often

// ---- the crash at exe + 0xB8574F (modeguard.cpp, SH2-145 / F-668) ----
constexpr bool MODEGUARD_ON = true;
constexpr const wchar_t* MODEGUARD_OFF_FILE = L"sh2vr_nomodeguard.txt";       // present at the start = not installed
constexpr unsigned MODEGUARD_CALLS_RVA[2] = {0x2AD52A2, 0x2AD2B4B};           // the two calls whose answer the game reads without a test
constexpr unsigned MODEGUARD_REAL_RVA = 0x2AE8D70;                            // what they call: the game mode's manager at + 0x400, or null
constexpr size_t MODEGUARD_GETWORLD_SLOT = 0x188;                             // an object's own "which world am I in" (exe + 0x5088C5E calls it)
constexpr size_t MODEGUARD_WORLD_MODE = 0x150;                                // the world's game mode (exe + 0x29E0F13 reads it)
constexpr int MODEGUARD_NAMES = 12;                                           // this many askers are named in the log, no more

// ---- the bounce light's pictures wiped at their making, a test switch (bouncewipe.cpp, SH2-082; note 2026-12-31) ----
constexpr const wchar_t* BOUNCEWIPE_FILE = L"sh2vr_bouncewipe.txt";         // 1, 2 or 3 in it = on, that level; 0 or no file = off (read live)
constexpr unsigned BOUNCEWIPE_HANDLE_RVA = 0xFB1320;                        // the engine's "write handle for a picture" (builder, request, flags); the picture is read from request + 8
constexpr unsigned BOUNCEWIPE_WIPE_FLOAT_RVA = 0x4029F70;                   // the engine's wipe through a write handle, float (builder, handle, four floats, pass kind); used by it at exe + 0x359EE22
constexpr unsigned BOUNCEWIPE_WIPE_WHOLE_RVA = 0x4029F90;                   // the same for whole-number pictures (four 32-bit numbers); used by it at exe + 0x359FBA5 on the adaptive probes' header
constexpr uint8_t BOUNCEWIPE_PASS_KIND = 2;                                 // what the engine hands its own wipes at exe + 0x359EE1C (a compute pass)
constexpr uint8_t BOUNCEWIPE_KNOWN_HANDLE[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57};   // the three functions' first bytes, read from the exe 2026-12-31
constexpr uint8_t BOUNCEWIPE_KNOWN_FLOAT[] = {0x48, 0x83, 0xEC, 0x38, 0x41, 0x0F, 0x10, 0x00, 0x4C, 0x8D, 0x44, 0x24, 0x20, 0x0F, 0x29, 0x44};
constexpr uint8_t BOUNCEWIPE_KNOWN_WHOLE[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57};
constexpr float BOUNCEWIPE_LOOK_S = 0.5f;                                   // how often the switch file is looked for
// THE FINER STORE (b266, SH2-082, the uncover glow): the number format of the bounce light's three light pictures, changed at their making.
// The game asks (read in the exe 2027-01-01, both in the main function and in the time blend): DiffuseIndirect = four half floats (0x0A),
// BackfaceDiffuseIndirect and RoughSpecularIndirect = the small 11/11/10-bit floats (0x09). A memory of 64 pictures adds 1/64 of each new one,
// and the card cuts what the format cannot hold DOWNWARDS, so the settled light sinks below the true level (note 2027-01-01i sections 13, 14).
constexpr const wchar_t* FINESTORE_FILE = L"sh2vr_finestore.txt";           // two numbers, "<main> <side>": 0 = as the game asks, 16 = half floats, 32 = 32-bit floats; one number = both; no file = the two below (read live)
constexpr int FINESTORE_MAIN = 0;                                           // DiffuseIndirect with no file
constexpr int FINESTORE_SIDE = 16;                                          // the backface and rough-specular pictures with no file. b267: ON (half floats): proven on the real headset 2027-01-01 (note 2027-01-01j): the settled light no darker than a raw picture, the uncover glow gone; a file with 0 = as the game asks
constexpr uint8_t FINESTORE_GAME_MAIN = 0x0A, FINESTORE_GAME_SIDE = 0x09;   // what the game asks; anything else in a description is left alone
constexpr uint8_t FINESTORE_HALF = 0x0A, FINESTORE_FULL = 0x01;             // four half floats; four 32-bit floats (the format the probes' positions already use)
constexpr float BOUNCEWIPE_SAY_S = 30.0f;                                   // a count line at most this often while on

// ---- who takes the game mode away (modewatch.cpp, SH2-145; note 2026-12-31) ----
constexpr bool MODEWATCH_ON = true;
constexpr const wchar_t* MODEWATCH_OFF_FILE = L"sh2vr_nomodewatch.txt";       // present at the start = not installed
constexpr size_t MODEWATCH_FLAGS_OFFSET = 8;                                 // an object's flag word, right behind its function table (the engine's public layout)
constexpr uint32_t MODEWATCH_REMOVED_BITS = 0x60000000;                      // the two flag bits the engine mirrors "being removed" into (its public headers, taken from memory: the log prints the whole word)
constexpr int MODEWATCH_STACK = 12;                                          // this many steps of "where the call came from"

// ---- the guard one level higher: no game mode = the tick is left out (tickguard.cpp, SH2-145; note 2026-12-31) ----
constexpr bool TICKGUARD_ON = true;
constexpr const wchar_t* TICKGUARD_OFF_FILE = L"sh2vr_notickguard.txt";       // present at the start = not installed
constexpr unsigned TICKGUARD_JAMES_RVA = 0x2AB63B0;                          // James's own tick: the engine's tick, then fifteen parts by their own tick (the third crash's chain passes exe + 0x2AB6412)
constexpr unsigned TICKGUARD_JAMES_SLOT_RVA = 0x66A2E30;                     // the one function-table entry that holds it
constexpr unsigned TICKGUARD_PARTS_RVA = 0x2AFCD80;                          // the tick of a part that ticks its own sub-parts (the first two crashes)
constexpr unsigned TICKGUARD_PARTS_SLOTS_RVA[11] = {0x669AD30, 0x66F2548, 0x66F2A10, 0x66F2ED8, 0x66F33A0, 0x66F3868, 0x66F3D30, 0x66F41F8, 0x6724E80, 0x679B1C0, 0x679B688};   // the eleven entries that hold it

// ---- one far-light store for both eyes, a test switch (farshare.cpp, SH2-091; note 2026-12-31) ----
constexpr const wchar_t* FARSHARE_FILE = L"sh2vr_farshare.txt";             // 1 = the main store, 2 = also the see-through things' store; 0 or no file = off (read live)
constexpr unsigned FARSHARE_UPDATE_RVA = 0x350E0A0;                          // the far-light store's update ("UpdateRadianceCaches"): builder, inputs, the list of stores, four more values
constexpr unsigned FARSHARE_UPDATE_CALLS_RVA[3] = {0x35A0EF4, 0x358A1F5, 0x34CB6FF};   // its three calls: the bounce light, the see-through lighting, the other bounce-light method
constexpr unsigned FARSHARE_PLACE_RVA = 0x350DD20;                           // the routine that places a store's grids around the eye (the eye's position: view + 0xA68)
constexpr unsigned FARSHARE_PLACE_CALL_RVA = 0x350E293;                      // its one call, inside the update
constexpr size_t FARSHARE_VIEW_RECORD = 0x2488;                              // view -> its eye record
constexpr size_t FARSHARE_FRAME_COUNT = 0x5E8;                               // the eye record's own frame count (what the update stamps a store's entries with, exe + 0x350F810)
constexpr float FARSHARE_SAY_S = 10.0f;                                      // a count line this often while on

// The New Game crash (SH2-142): the engine's end-of-frame loop steps past the end of a list that grew under its walk (endwalk.h).
constexpr bool ENDWALK_ON = true;
constexpr const wchar_t* ENDWALK_OFF_FILE = L"sh2vr_noendwalk.txt";           // present at the start = not installed
constexpr unsigned ENDWALK_LOOP_RVA = 0x4C60C28;                             // the read of one entry in the loop
constexpr unsigned ENDWALK_OVER_RVA = 0x4C60C66;                             // where the game goes on when the walk is over
constexpr const wchar_t* BODYHOLD_OFF_FILE = L"sh2vr_nobodyhold.txt";         // a test only: present at the start = James's body is touched behind the load screen again (b208's way), so the crash's scene can come up
constexpr int ENDWALK_LINES = 40;                                            // this many log lines a run, no more

// ---- black all round while the load screen is up (loadblack.cpp, SH2-073 / SH2-089) ----
constexpr bool LOADBLACK_ON = true;
constexpr const wchar_t* LOADBLACK_OFF_FILE = L"sh2vr_noloadblack.txt";   // present = off (looked at when a load screen comes)
constexpr float LOADBLACK_LOOK_S = 0.1f;                 // how often the load screen is looked for
constexpr int LOADBLACK_GONE_LOOKS = 2;                  // it has to be gone this many looks running: a one-frame gap is not the end
constexpr float LOADBLACK_FADE_IN_S = 1.0f;              // then the world comes up over this long (1.5 until b239; the black now stays longer before it)
constexpr float LOADBLACK_AFTER_REFRESH_S = 0.5f;        // b240 (SH2-213): the black stays until the load's light refresh has run, and this long after, for the light to gather
constexpr float LOADBLACK_REFRESH_MAX_S = 5.0f;          // b240: but never longer than this after the load screen went
constexpr float LOADBLACK_MAX_S = 300.0f;                // up longer than this: let go by time, said in the log (never black for good)
constexpr int LOADBLACK_LOG_MAX = 60;
constexpr int LOADSCREEN_LISTS_MAX = 10;                 // widget lists written per run (loadscreen.cpp)

// ---- what the long frames are made of (hitchlog.cpp, SH2-064, dev only) ----
constexpr const wchar_t* HITCHLOG_FILE = L"sh2vr_hitchlog.txt";   // present = on; one number in it = the long frame in ms
constexpr float HITCHLOG_LONG_MS = 20.0f;                // 72 Hz is 13.9 ms: one frame missed
constexpr float HITCHLOG_BREAK_MS = 1000.0f;             // longer than this is a load or a pause of the game: not counted
constexpr float HITCHLOG_SUMMARY_S = 30.0f;
constexpr int HITCHLOG_LINES_MAX = 600;                  // long frames written out one by one per run (the summaries go on)

} // namespace sh2vr::settings
