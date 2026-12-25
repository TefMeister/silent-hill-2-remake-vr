// oldercard_test.cpp -- the choices of the launcher's older-card option (src/oldercard_text.h), SH2-076.
// bash dev-archive/native/tests/run.sh runs it. The option with real files: bash dev-archive/launcher/tests/oldercard_files.sh
#include <cstdio>

#include "../src/oldercard_text.h"

namespace {
int g_fail = 0;
void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); if (!ok) ++g_fail; }
}  // namespace

int main() {
    using namespace oldercard_text;
    check(card_series(L"NVIDIA GeForce RTX 3080 Ti") == 30 && card_series(L"NVIDIA GeForce RTX 3050 Laptop GPU") == 30, "RTX 30 cards, laptops too");
    check(card_series(L"NVIDIA GeForce RTX 2060 SUPER") == 20 && card_series(L"NVIDIA GeForce RTX 2080") == 20, "RTX 20 cards");
    check(card_series(L"NVIDIA GeForce RTX 5080") == 0 && card_series(L"NVIDIA GeForce RTX 4070 Ti") == 0, "newer cards are not meant");
    check(card_series(L"NVIDIA GeForce GTX 1080") == 0 && card_series(L"AMD Radeon RX 3000") == 0 && card_series(L"") == 0 && card_series(L"GeForce RTX 3") == 0, "nor GTX, AMD, no card, half a name");
    check(card_series(L"NVIDIA RTX 2000 Ada Generation") == 0, "a work card that reuses the number is not an RTX 20");

    auto l = loaders();
    check(pick_loader(l) == size_t{0}, "nothing there: version.dll");
    l[0].there = true;
    check(pick_loader(l) == size_t{1}, "version.dll is somebody else's: winmm.dll");
    l[1].there = l[1].ours = true;
    check(pick_loader(l) == size_t{1}, "ours is winmm.dll already: the same one again");
    l[0].there = false;
    check(pick_loader(l) == size_t{1}, "... also when version.dll came free: never two at once");
    l = loaders();
    for (auto& n : l) n.there = true;
    check(!pick_loader(l).has_value(), "every name taken: nothing is placed");

    std::wstring ini = L"; note\r\n[General]\r\n; Mode=Off is a comment\r\nEnabled=1\r\n\r\n[DLSSG]\r\nMode=Quality\r\n[SuperResolution]\r\nMode=Off\r\n[RayReconstruction]\r\nMode=Off\r\n";
    const std::wstring want = L"; note\r\n[General]\r\n; Mode=Off is a comment\r\nEnabled=0\r\n\r\n[DLSSG]\r\nMode=Quality\r\n[SuperResolution]\r\nMode=Auto-PERF\r\n[RayReconstruction]\r\nMode=Off\r\n";
    check(fit_settings(ini) && ini == want, "the settings: two lines changed, each in its own section, the rest as it was");
    check(fit_settings(ini) && ini == want, "a second time changes nothing more");
    std::wstring other = L"[General]\nEnabled=1\n[Upscaling]\nMode=Off\n", before = other;
    check(!fit_settings(other) && other == before, "a settings file we do not know is refused and left as it was");
    std::printf("%s\n", g_fail ? "oldercard_test: FAILED" : "oldercard_test: all passed");
    return g_fail ? 1 : 0;
}
