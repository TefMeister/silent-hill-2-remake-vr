// oldercard_text.h -- the choices of the older-card option (no Windows, no files), so tests/oldercard_test.cpp can run
// them. See oldercard.h.
#pragma once

#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace oldercard_text {

// 20 or 30 when the card is a GeForce RTX of that series, 0 for every other card. Only "GeForce RTX" counts: the work
// cards reuse the numbers for newer chips ("NVIDIA RTX 2000 Ada Generation").
inline int card_series(const std::wstring& card) {
    const std::wstring head = L"GeForce RTX ";
    const size_t at = card.find(head);
    if (at == std::wstring::npos) return 0;
    const std::wstring number = card.substr(at + head.size(), 4);
    if (number.size() != 4) return 0;
    for (wchar_t c : number) if (c < L'0' || c > L'9') return 0;
    if (number[0] == L'2' && number[1] == L'0') return 20;
    if (number[0] == L'3' && number[1] == L'0') return 30;
    return 0;
}

// The names the tool can be loaded under, in the order they are tried; the game loads each of them by itself.
struct Loader {
    std::wstring name;       // as it must be called beside the game's exe
    std::wstring from;       // where it lies in the tool's download
    bool there = false;      // a file of that name is beside the exe already
    bool ours = false;       // ... and the launcher put it there for this option
};

inline std::vector<Loader> loaders() {
    return {{L"version.dll", L"version.dll"}, {L"winmm.dll", L"alternatives\\winmm.dll"}, {L"dbghelp.dll", L"alternatives\\dbghelp.dll"}};
}

// Which name to use: the one we used before (never two at once), else the first that is free. Somebody else's file is
// never replaced: version.dll is also the loader of the 21 Sacraments patch.
inline std::optional<size_t> pick_loader(const std::vector<Loader>& list) {
    for (size_t i = 0; i < list.size(); ++i) if (list[i].there && list[i].ours) return i;
    for (size_t i = 0; i < list.size(); ++i) if (!list[i].there) return i;
    return std::nullopt;
}

// Sets one key inside one [section] of an ini text; every other line stays as it is. false = the key is not in that
// section: then the text is not the one we know, and nothing may be guessed.
inline bool set_in_section(std::wstring& text, const std::wstring& section, const std::wstring& key, const std::wstring& value) {
    std::wistringstream in(text);
    std::wstring line, out;
    bool inside = false, done = false;
    while (std::getline(in, line)) {
        const bool cr = !line.empty() && line.back() == L'\r';
        if (cr) line.pop_back();
        if (!line.empty() && line[0] == L'[') inside = line.rfind(L"[" + section + L"]", 0) == 0;
        if (inside && !done && line.rfind(key + L"=", 0) == 0) { line = key + L"=" + value; done = true; }
        out += line;
        if (cr) out += L'\r';
        out += L'\n';
    }
    if (done) text = out;
    return done;
}

// The tool's own settings file, made to do the one thing it is here for: faster DLSS at Performance and Ultra
// Performance. Its frame generation goes off: it is for a flat screen, our VR picture cannot use it.
inline bool fit_settings(std::wstring& text) {
    std::wstring t = text;
    if (!set_in_section(t, L"General", L"Enabled", L"0")) return false;
    if (!set_in_section(t, L"SuperResolution", L"Mode", L"Auto-PERF")) return false;
    text = t;
    return true;
}

} // namespace oldercard_text
