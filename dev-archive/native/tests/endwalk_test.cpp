// endwalk_test.cpp -- the New Game crash (SH2-142) without the game running: the game's OWN loop (exe + 0x4C60C10 to C66) and its step
// function (exe + 0xB6AE80) are taken from the exe on this PC, put in a page of ours and walked over a list that grows under the walk, first
// as they are, then with endwalk's few bytes in them. No exe here = the parts that need it are skipped and said so. Run by tests/run.sh.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

#include "../src/endwalk_code.h"
#include "../src/nearpage.h"

namespace ec = sh2vr::endwalk_code;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct Entry { void* component; int32_t next, id; };
struct List {                                    // the engine's sparse list, as the loop reads it
    Entry* data; int32_t num, max; uint32_t bits[4]; uint32_t* many; int32_t places, places_max, first_free, num_free;
};
static_assert(offsetof(List, bits) == 0x10 && offsetof(List, many) == 0x20 && offsetof(List, places) == 0x28 && offsetof(List, num_free) == 0x34);
struct Step { int32_t word; uint32_t bit; uint32_t* marks; uint32_t mask; int32_t place, base, pad; };   // rbp + 0x18 in the loop
struct Frame { uint8_t before[0x10]; List* list; Step step; uint8_t after[0x60]; };
static_assert(offsetof(Frame, step) == 0x18);

struct Component { void** table; uint32_t flags_pad; uint32_t pad[32]; uint8_t mark; uint8_t rest[0x73]; int id; };
static Entry g_entries[64]; static uint32_t g_many[4]; static List g_list; static Component g_c[64], g_rubbish;
static std::string g_seen; static int g_scene;

static void in_use(int i, bool on) { uint32_t* w = (g_list.many ? g_list.many : g_list.bits) + i / 32; if (on) *w |= 1u << (i % 32); else *w &= ~(1u << (i % 32)); }
static void take_off(int i) { in_use(i, false); g_entries[i].component = reinterpret_cast<void*>(0x100000007ull); ++g_list.num_free; }   // what the engine leaves behind: two numbers

static void finish(Component* c) {               // a component finishes: slot 0x310
    if (c == &g_rubbish) { g_seen += "RUBBISH "; g_list.places = 2; return; }   // so that the unguarded walk meets its old end and stops
    g_seen += std::to_string(c->id) + " ";
    if (g_scene == 1 && c->id == 1) {            // the crash's scene: a third is put on, then all three are taken off
        g_list.places = 3; g_list.num = 3; in_use(2, true); take_off(0); take_off(1); take_off(2);
        g_entries[3].component = &g_rubbish;     // what lies behind the list (in the game: a number, and the crash)
    }
    if (g_scene == 2 && c->id == 0) take_off(1); // an entry ahead of the walk is taken off
    if (g_scene == 3 && c->id == 1) { g_list.places = 3; g_list.num = 3; in_use(2, true); g_entries[2].component = &g_c[2]; }   // a third is put on and stays
}

static void fill(int n, bool many) {
    static void* table[0x320 / 8];
    table[0x310 / 8] = reinterpret_cast<void*>(&finish);
    std::memset(&g_list, 0, sizeof g_list); std::memset(g_entries, 0, sizeof g_entries); std::memset(g_many, 0, sizeof g_many); g_seen.clear();
    g_list.data = g_entries; g_list.num = n; g_list.max = 64; g_list.places = n; g_list.places_max = 128; if (many) g_list.many = g_many;
    for (int i = 0; i < 64; ++i) { g_c[i] = {}; g_c[i].table = table; g_c[i].id = i; g_c[i].mark = 0xFF; }
    g_rubbish = {}; g_rubbish.table = table;
    for (int i = 0; i < n; ++i) { g_entries[i].component = &g_c[i]; in_use(i, true); }
}

int main() {
    static_assert(offsetof(Component, mark) == 0x8C && offsetof(Component, flags_pad) == 8);
    uint8_t* page = sh2vr::page_near(reinterpret_cast<const uint8_t*>(&main), 0x70000000ull);
    check(page != nullptr, "a page within reach");
    if (page == nullptr) return 1;
    uint8_t loop[sizeof ec::LOOP]; std::memcpy(loop, ec::LOOP, sizeof loop);
    check(ec::as_found(loop), "the loop as found is known");
    loop[13] ^= 1; check(!ec::as_found(loop), "one byte different: not touched");

    const std::string path = "C:/Steam/steamapps/common/SILENT HILL 2/SHProto/Binaries/Win64/SHProto-Win64-Shipping.exe";
    std::string back = path; for (char& c : back) if (c == '/') c = static_cast<char>(92);
    HMODULE m = LoadLibraryExA(back.c_str(), nullptr, LOAD_LIBRARY_AS_IMAGE_RESOURCE);   // laid out as in memory, nothing of it is run or changed
    if (m == nullptr) { std::printf("SKIPPED: the game is not on this PC (%s): its own loop was not walked\nendwalk_test: %d passed, %d failed\n", path.c_str(), g_pass, g_fail); return g_fail != 0; }
    const uint8_t* game = reinterpret_cast<const uint8_t*>(reinterpret_cast<uintptr_t>(m) & ~uintptr_t{3});
    check(ec::as_found(game + 0x4C60C28), "the game on this PC has that loop");
    if (g_fail != 0) return 1;

    uint8_t *walk = page + 0x100, *step = page + 0x400, *stub = page + 0x600;
    std::memcpy(step, game + 0xB6AE80, 0xA0);
    size_t n = 0;
    auto put = [&](std::initializer_list<int> b) { for (const int x : b) walk[n++] = static_cast<uint8_t>(x); };
    put({0x53, 0x56, 0x57, 0x55, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x20});   // push rbx rsi rdi rbp r12 r14 r15; sub rsp, 0x20
    put({0x48, 0x89, 0xCF, 0x48, 0x89, 0xD5, 0x4C, 0x8D, 0x79, 0x10, 0x45, 0x89, 0xC6});         // rdi = list; rbp = frame; r15 = its marks; r14d = the end
    uint8_t* top = walk + n;                                                                      // = exe + 0x4C60C10
    std::memcpy(top, game + 0x4C60C10, 0x56); n += 0x56;
    const int32_t rel = static_cast<int32_t>(step - (top + 0x4F + 5));
    check(top[0x4F] == 0xE8, "the call of the step function is where it was read"); std::memcpy(top + 0x50, &rel, 4);
    uint8_t* over = walk + n;                                                                     // = exe + 0x4C60C66
    put({0x48, 0x83, 0xC4, 0x20, 0x41, 0x5F, 0x41, 0x5E, 0x41, 0x5C, 0x5D, 0x5F, 0x5E, 0x5B, 0xC3});
    DWORD old = 0;
    check(VirtualProtect(page, 0x1000, PAGE_EXECUTE_READWRITE, &old) != 0, "the page may run");
    auto go = [&](int count, bool many, int scene) {
        fill(count, many); g_scene = scene;
        Frame f{}; f.list = &g_list; f.step.marks = g_list.bits; f.step.mask = 0xFFFFFFFFu; f.step.place = 0;
        reinterpret_cast<void (*)(Step*)>(step)(&f.step);                                         // the first entry in use
        reinterpret_cast<void (*)(List*, Frame*, int)>(walk)(&g_list, &f, g_list.places);
        return g_seen;
    };
    // the game as it is
    check(go(2, false, 0) == "0 1 ", "as it is: two entries, both finish");
    check(go(40, true, 0).size() > 100, "as it is: forty entries");
    check(go(2, false, 1) == "0 1 RUBBISH ", "AS IT IS, THE CRASH: the list grew and was emptied under the walk: it reads what lies behind it");
    // with the guard
    volatile long past = 0, gone = 0;
    const size_t size = ec::write_stub(stub, top + 0x18 + ec::BACK, over, &past, &gone);
    check(size <= ec::STUB_MAX, "the few bytes fit");
    ec::write_site(top + 0x18 + ec::SITE, top + 0x18 + ec::SITE, stub);
    FlushInstructionCache(GetCurrentProcess(), page, 0x1000);
    check(go(2, false, 0) == "0 1 " && g_c[0].mark == 0xFB && g_c[1].mark == 0xFB && past == 0 && gone == 0, "guarded: two entries, both finish and are marked done, nothing counted");
    std::string forty; for (int i = 0; i < 40; ++i) forty += std::to_string(i) + " ";
    check(go(40, true, 0) == forty && past == 0 && gone == 0, "guarded: forty entries in order (marks in their own memory)");
    check(go(0, false, 0).empty() && past == 0, "guarded: an empty list");
    check(go(2, false, 1) == "0 1 " && past == 1 && gone == 0, "GUARDED, THE CRASH'S SCENE: the walk is over, counted once");
    check(go(3, false, 2) == "0 2 " && past == 1, "guarded: an entry taken off ahead of the walk is left out");
    check(go(2, false, 3) == "0 1 " && past == 1, "guarded: a third that stays on: the walk stops at its old end, as the engine does");
    std::printf("endwalk_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
