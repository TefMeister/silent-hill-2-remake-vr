// callpatch.h -- the four bytes after a call's E8 written so that no thread can run half of them: every other thread
// is stopped, and none may stand on one of the calls. What reflwipe.cpp and bouncewipe.cpp each carry a copy of; new
// modules use this one (stripfill.cpp, 2027-01-02).
#pragma once

#include <windows.h>
#include <tlhelp32.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace sh2vr::callpatch {

struct Write { uint8_t* call; int32_t rel; };   // the call's E8 byte, and the four bytes to stand after it

// true = every write was made. false = nothing is changed (a thread stood on a call, or memory would not open): try again later.
inline bool write_all(const Write* writes, int n) {
    const DWORD me = GetCurrentThreadId(), pid = GetCurrentProcessId();
    std::vector<HANDLE> stopped;
    stopped.reserve(4096);   // no memory may be asked for once a thread is stopped: it could hold the heap's lock
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    THREADENTRY32 te{}; te.dwSize = sizeof te;
    bool inside = false;
    if (Thread32First(snap, &te)) do {
        if (te.th32OwnerProcessID != pid || te.th32ThreadID == me || stopped.size() >= 4096) continue;
        HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, te.th32ThreadID);
        if (t == nullptr) continue;
        if (SuspendThread(t) == static_cast<DWORD>(-1)) { CloseHandle(t); continue; }
        stopped.push_back(t);
        CONTEXT c{}; c.ContextFlags = CONTEXT_CONTROL;
        if (!GetThreadContext(t, &c)) continue;
        for (int i = 0; i < n; ++i) {
            const uintptr_t call = reinterpret_cast<uintptr_t>(writes[i].call);
            if (c.Rip >= call && c.Rip < call + 5) inside = true;
        }
    } while (Thread32Next(snap, &te));
    CloseHandle(snap);
    bool done = false;
    if (!inside) {
        int32_t before[16] = {};
        int written = 0;
        done = n <= 16;
        for (int i = 0; i < n && done; ++i) {
            uint8_t* at = writes[i].call + 1;
            std::memcpy(&before[i], at, 4);
            DWORD old = 0;
            if (!VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) { done = false; break; }
            std::memcpy(at, &writes[i].rel, 4);
            VirtualProtect(at, 4, old, &old);
            FlushInstructionCache(GetCurrentProcess(), at, 4);
            ++written;
        }
        for (int i = 0; i < written && !done; ++i) {   // half done cannot stay: undone
            uint8_t* at = writes[i].call + 1;
            DWORD old = 0;
            if (VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) { std::memcpy(at, &before[i], 4); VirtualProtect(at, 4, old, &old); FlushInstructionCache(GetCurrentProcess(), at, 4); }
        }
    }
    for (HANDLE t : stopped) { ResumeThread(t); CloseHandle(t); }
    return done;
}

} // namespace sh2vr::callpatch
