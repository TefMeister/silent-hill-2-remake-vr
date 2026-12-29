// sehprobe.h -- PROBE (F-782): runs one call and, when it crashes inside the game, writes the chain of calls to the log before the crash goes its way.
#pragma once
#include <windows.h>
#include "common.h"
namespace sh2vr::sehprobe {
inline int walk(EXCEPTION_POINTERS* ep, const char* what, int n) {
    CONTEXT c = *ep->ContextRecord;
    const auto base = (uint64_t)GetModuleHandleW(nullptr);
    LOGW("%s sehprobe: %s %d: code %08X at game+%llx; rcx %llx rdx %llx r8 %llx r14 %llx r15 %llx rdi %llx", TAG, what, n, (unsigned)ep->ExceptionRecord->ExceptionCode, (unsigned long long)(c.Rip - base),
         (unsigned long long)c.Rcx, (unsigned long long)c.Rdx, (unsigned long long)c.R8, (unsigned long long)c.R14, (unsigned long long)c.R15, (unsigned long long)c.Rdi);
    for (int i = 0; i < 28 && c.Rip != 0; ++i) {
        DWORD64 img = 0; auto* f = RtlLookupFunctionEntry(c.Rip, &img, nullptr);
        LOGW("%s sehprobe:   %2d %s+%llx (function starts at +%llx)", TAG, i, img == base ? "game" : "other", (unsigned long long)(c.Rip - (img ? img : base)), f != nullptr ? (unsigned long long)f->BeginAddress : 0ull);
        if (f == nullptr) { c.Rip = *(DWORD64*)c.Rsp; c.Rsp += 8; continue; }
        void* h = nullptr; DWORD64 est = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, img, c.Rip, f, &c, &h, &est, nullptr);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
inline void run(void (*fn)(void*), void* p, const char* what, int n) { __try { fn(p); } __except (walk(GetExceptionInformation(), what, n)) {} }
template <class F> void call(const char* what, int n, F f) { run([](void* p) { (*(F*)p)(); }, &f, what, n); }
} // namespace sh2vr::sehprobe
