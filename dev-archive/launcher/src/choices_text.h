// choices_text.h -- THE PLAYER'S CHOICES AS TEXT (header-only, no Windows calls: tested on made-up text by
// tests/choices_test.cpp). See choices.h for what each choice does.
#pragma once
#include <string>

namespace choices_text {

// The five PC strengths, weakest first. The names are the preset files' (presets/sh2vr-preset-<name>.txt).
inline constexpr const wchar_t* STRENGTHS[] = {L"weak", L"mid-tier", L"strong", L"beefy", L"max"};
inline constexpr const wchar_t* STRENGTH_LABELS[] = {L"Weak", L"Mid-tier", L"Strong", L"Beefy", L"Max"};
inline constexpr int STRENGTH_COUNT = 5;
inline constexpr int STRENGTH_DEFAULT = 3;   // beefy: the mod as it is on our own PC (changes nothing)

struct Choices {
    bool vanilla = false;                 // false = The Twisted Nightmare (our own changes included)
    int strength = STRENGTH_DEFAULT;      // index into STRENGTHS
    bool ofxr = false;                    // OFXR-Bridge (frame generation, a separate program) started with the game
    bool afw = false;                     // the alternate-eye frame warp of PureDark's UEVR build
    bool cheeky = false;                  // Cheeky Foveated DLSS (a separate UEVR plugin, the player's own download) placed in the profile
    bool operator==(const Choices&) const = default;
};

inline std::wstring lower_trim(std::wstring s) {
    while (!s.empty() && (s.back() == L' ' || s.back() == L'\t' || s.back() == L'\r' || s.back() == L'\n')) s.pop_back();
    size_t a = 0;
    while (a < s.size() && (s[a] == L' ' || s[a] == L'\t' || s[a] == 0xFEFF)) ++a;
    s.erase(0, a);
    for (auto& c : s) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c - L'A' + L'a');
    return s;
}

// -1 when the name is none of the five ("mid" and "midtier" are taken for "mid-tier")
inline int strength_index(const std::wstring& name) {
    std::wstring n = lower_trim(name);
    if (n == L"mid" || n == L"midtier" || n == L"mid tier") n = L"mid-tier";
    for (int i = 0; i < STRENGTH_COUNT; ++i) if (n == STRENGTHS[i]) return i;
    return -1;
}

inline bool is_on(const std::wstring& v) { const std::wstring s = lower_trim(v); return s == L"on" || s == L"yes" || s == L"1" || s == L"true"; }

inline std::wstring format(const Choices& c) {
    std::wstring s = L"# Silent Hill 2 VR: what was chosen in the launcher. Written by SH2VR.exe; change it there.\n";
    s += std::wstring(L"mode=") + (c.vanilla ? L"vanilla" : L"nightmare") + L"\n";
    s += std::wstring(L"strength=") + STRENGTHS[c.strength] + L"\n";
    s += std::wstring(L"ofxr=") + (c.ofxr ? L"on" : L"off") + L"\n";
    s += std::wstring(L"afw=") + (c.afw ? L"on" : L"off") + L"\n";
    s += std::wstring(L"cheeky=") + (c.cheeky ? L"on" : L"off") + L"\n";
    return s;
}

// Unknown lines and unknown values are left out: the default stands for them.
inline Choices parse(const std::wstring& text) {
    Choices c;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find(L'\n', pos);
        if (end == std::wstring::npos) end = text.size();
        const std::wstring line = text.substr(pos, end - pos);
        pos = end + 1;
        const size_t eq = line.find(L'=');
        if (eq == std::wstring::npos || lower_trim(line).rfind(L"#", 0) == 0) continue;
        const std::wstring key = lower_trim(line.substr(0, eq)), val = lower_trim(line.substr(eq + 1));
        if (key == L"mode") c.vanilla = val == L"vanilla";
        else if (key == L"strength") { const int i = strength_index(val); if (i >= 0) c.strength = i; }
        else if (key == L"ofxr") c.ofxr = is_on(val);
        else if (key == L"afw") c.afw = is_on(val);
        else if (key == L"cheeky") c.cheeky = is_on(val);
    }
    return c;
}

// the mod's own switch file for the two ways to play (native/src/gameprofile.h reads its first word)
inline std::wstring profile_switch_text(bool vanilla) {
    return vanilla ? L"vanilla\n# The game's own content: none of our additions (no new guns). Written by the launcher.\n"
                   : L"nightmare\n# The Twisted Nightmare: our own changes included. Written by the launcher.\n";
}

}  // namespace choices_text
