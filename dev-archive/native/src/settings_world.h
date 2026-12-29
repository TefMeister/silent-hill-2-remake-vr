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
constexpr float LOADBLACK_FADE_IN_S = 1.5f;              // then the world comes up over this long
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
