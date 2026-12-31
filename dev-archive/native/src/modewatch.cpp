// modewatch.cpp -- see modewatch.h.
#include "modewatch.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::modewatch {

namespace {
bool g_done = false, g_on = false, g_hooked = false;
API::UClass* g_protected[3] = {};      // game mode, game state, player controller (their base classes)
ue::Held g_mode;                       // the game mode seen at the last look
API::UObject* g_world = nullptr;
bool g_marked_said = false, g_gone_said = false;
unsigned long long g_frame = 0;

std::atomic<unsigned> g_script_removals{0};   // through the hook, since the last look (any thread)
unsigned g_own_removals = 0;                  // through ue::destroy_actor, since the last look
std::string g_last_own = "none yet";          // who and what, the last of ours

API::UObject* world_now() {
    API::UObject* engine = reinterpret_cast<API::UObject*>(API::get()->get_engine());
    auto** vp = ue::prop<API::UObject*>(engine, L"GameViewport");
    if (vp == nullptr || *vp == nullptr) return nullptr;
    auto** world = ue::prop<API::UObject*>(*vp, L"World");
    return world != nullptr ? *world : nullptr;
}
API::UObject* mode_of(API::UObject* world) {
    auto** m = world != nullptr ? ue::prop<API::UObject*>(world, L"AuthorityGameMode") : nullptr;
    return m != nullptr ? *m : nullptr;
}
uint32_t flags_of(API::UObject* o) {   // an object's flag word, right behind its function table
    __try { return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(o) + settings::MODEWATCH_FLAGS_OFFSET); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

bool is_protected(API::UObject* o) {
    for (API::UClass* c : g_protected) if (c != nullptr && o->is_a(c)) return true;
    return false;
}

// where a call came from: up to 12 return addresses as module + offset
std::string came_from() {
    void* frames[settings::MODEWATCH_STACK] = {};
    const USHORT n = RtlCaptureStackBackTrace(1, settings::MODEWATCH_STACK, frames, nullptr);
    std::string s;
    for (USHORT i = 0; i < n; ++i) {
        HMODULE m = nullptr; char path[MAX_PATH] = {};
        const char* name = "?";
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCSTR>(frames[i]), &m) && m != nullptr
            && GetModuleFileNameA(m, path, sizeof path) != 0) {
            name = path;
            for (const char* p = path; *p != 0; ++p) if (*p == '\\' || *p == '/') name = p + 1;   // the file's name only: no folder goes into a log
        }
        char one[96];
        std::snprintf(one, sizeof one, "%s%s+0x%llX", i != 0 ? " < " : "", name, static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(frames[i]) - reinterpret_cast<uintptr_t>(m)));
        s += one;
    }
    return s;
}

// the scripted "remove this actor", before the game runs it. False = the game's own routine is skipped.
bool on_destroy_pre(API::UFunction*, API::UObject* actor, void*, void*) {
    g_script_removals.fetch_add(1, std::memory_order_relaxed);
    if (actor == nullptr || !is_protected(actor)) return true;
    LOGW("%s modewatch: REFUSED: a script asked to remove %s (thread %lu); the call came from: %s", TAG, ue::name_of(actor).c_str(), GetCurrentThreadId(), came_from().c_str());
    return false;
}

void install() {
    g_protected[0] = ue::find_class(L"Class /Script/Engine.GameModeBase");
    g_protected[1] = ue::find_class(L"Class /Script/Engine.GameStateBase");
    g_protected[2] = ue::find_class(L"Class /Script/Engine.PlayerController");
    auto* actor = ue::find_class(L"Class /Script/Engine.Actor");
    auto* fn = actor != nullptr ? actor->find_function(L"K2_DestroyActor") : nullptr;
    g_hooked = fn != nullptr && fn->hook_ptr(on_destroy_pre, nullptr);
    LOGI("%s modewatch: on: the hook on the scripted actor removal %s; our own removals go through one gate; the world's game mode is looked at every frame; protected kinds found: game mode %s, game state %s, player controller %s (SH2-145)", TAG,
         g_hooked ? "is set" : "FAILED", g_protected[0] ? "yes" : "NO", g_protected[1] ? "yes" : "NO", g_protected[2] ? "yes" : "NO");
}
} // namespace

bool may_remove(API::UObject* actor, const char* who) {
    if (!g_on || actor == nullptr) return true;
    if (is_protected(actor) || (g_mode.get() != nullptr && actor == g_mode.get())) {
        LOGW("%s modewatch: REFUSED: %s wanted to remove %s: that is not ours, the address it kept belongs to another object now (SH2-145)", TAG, who, ue::name_of(actor).c_str());
        return false;
    }
    ++g_own_removals;
    g_last_own = std::string(who) + " removed " + ue::name_of(actor);
    return true;
}

void tick(float) {
    if (!g_done) {
        g_done = true;
        const std::wstring off = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::MODEWATCH_OFF_FILE;
        g_on = settings::MODEWATCH_ON && GetFileAttributesW(off.c_str()) == INVALID_FILE_ATTRIBUTES;
        if (!g_on) { LOGI("%s modewatch: off", TAG); return; }
        install();
        return;
    }
    if (!g_on) return;
    ++g_frame;
    const unsigned scripts = g_script_removals.exchange(0, std::memory_order_relaxed);
    const unsigned own = g_own_removals; g_own_removals = 0;
    API::UObject* world = world_now();
    API::UObject* mode = mode_of(world);
    API::UObject* before = g_mode.get();
    if (world != g_world || (mode != nullptr && mode != before)) {
        if (mode != nullptr) LOGI("%s modewatch: the world %s has the game mode %s (flags 0x%08X)", TAG, ue::name_of(world).c_str(), ue::name_of(mode).c_str(), flags_of(mode));
        g_world = world; g_mode.set(mode); g_marked_said = false; g_gone_said = false;
        return;
    }
    if (mode != nullptr && !g_marked_said && (flags_of(mode) & settings::MODEWATCH_REMOVED_BITS) != 0) {
        g_marked_said = true;
        LOGW("%s modewatch: THE GAME MODE %s IS MARKED FOR REMOVAL since the last frame (flags 0x%08X, frame %llu). In that frame: %u removal(s) through the scripted route (ours go through it too), %u of them ours; our last: %s. No REFUSED line above = it went by the game's own compiled code.",
             TAG, ue::name_of(mode).c_str(), flags_of(mode), g_frame, scripts, own, g_last_own.c_str());
    }
    if (mode == nullptr && world != nullptr && g_mode.o != nullptr && !g_gone_said) {
        g_gone_said = true;
        LOGW("%s modewatch: THE WORLD'S GAME MODE FIELD IS EMPTY since the last frame (frame %llu, the world is still %s)%s. Our last removal: %s", TAG, g_frame, ue::name_of(world).c_str(),
             g_marked_said ? "; it was marked for removal before, see above" : "; it was NOT seen marked before: taken out without the mark", g_last_own.c_str());
    }
}

} // namespace sh2vr::modewatch
