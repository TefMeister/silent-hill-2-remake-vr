// weakerpc_text.h -- the words and numbers of the weaker-PC setting (no Windows, no files), so
// tests/weakerpc_test.cpp can run them. See weakerpc.h.
#pragma once

#include <optional>
#include <string>

namespace weakerpc_text {

// the plugin's "less to draw" levels (dev-archive/native/src/tuning.cpp, DRAW_ROWS): 1 = the build's own (only the
// savings nobody can see), 2 = the weaker-PC setting (+ no shadows of moving things from fixed lamps, no per-object
// shadow pass)
inline constexpr int LEVEL_FULL = 1;
inline constexpr int LEVEL_WEAKER = 2;

inline std::wstring trimmed_lower(std::wstring s) {
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r' || s.back() == L' ' || s.back() == L'\t')) s.pop_back();
    size_t i = 0;
    while (i < s.size() && (s[i] == L' ' || s[i] == L'\t' || s[i] == 0xFEFF)) ++i;
    s.erase(0, i);
    for (auto& c : s) if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
    return s;
}

// what was typed after --weaker-pc, or what the remembered file holds: on / off (yes / no, 1 / 0 taken too)
inline std::optional<bool> parse_choice(const std::wstring& typed) {
    const std::wstring s = trimmed_lower(typed);
    if (s == L"on" || s == L"yes" || s == L"1" || s == L"true") return true;
    if (s == L"off" || s == L"no" || s == L"0" || s == L"false") return false;
    return std::nullopt;
}

inline std::wstring remembered_text(bool on) { return on ? L"on\n" : L"off\n"; }
inline std::wstring switch_text(bool on) { return std::to_wstring(on ? LEVEL_WEAKER : LEVEL_FULL) + L"\n"; }

// does the plugin's switch file already say what the choice asks for? (then it is not written again)
inline bool switch_agrees(const std::wstring& file_text, bool on) {
    return trimmed_lower(file_text) == std::to_wstring(on ? LEVEL_WEAKER : LEVEL_FULL);
}

} // namespace weakerpc_text
