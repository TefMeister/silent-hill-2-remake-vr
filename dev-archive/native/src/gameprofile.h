// gameprofile.h -- TWO WAYS TO PLAY, CHOSEN IN THE INSTALLER (SH2-146, SH2-171; Tefa 2026-12-26 and 2026-12-27).
// Tefa, 2026-12-26: "Vanilla = the game as Bloober made it (no new guns, no extra enemies); the creative one =
// everything we add". 2026-12-27: the creative one is called THE TWISTED NIGHTMARE ("won't call it Visceral, that is
// for RE games only"): "the option to run the game as Vanilla, which will have no new guns, or... The twisted
// nightmare ... which will have our own changes included".
//
// ONE switch, read ONCE at the start: the file sh2vr_profile.txt in the profile, its first word `vanilla` or
// `nightmare`. No file, or any other word = nightmare (so every build before this one, and every dev run, is unchanged).
// The launcher writes the file (launcher/src/choices.cpp). What stands behind it so far: the new guns (newgun.cpp:
// no pickup lies in the world, no dev command, no draw from the holster). Everything else we add to the GAME'S
// CONTENT later asks vanilla() the same way. VR itself (hands, holsters, reloads by hand) is not content: it is in both.
#pragma once
#include <string>

namespace sh2vr::gameprofile {

// the text of the file -> true for vanilla. Pure: tested by tests/gameprofile_test.cpp.
inline bool parse_vanilla(const std::string& text) {
    size_t a = 0;
    while (a < text.size() && (text[a] == ' ' || text[a] == '\t' || text[a] == '\r' || text[a] == '\n' || (unsigned char)text[a] == 0xEF || (unsigned char)text[a] == 0xBB || (unsigned char)text[a] == 0xBF)) ++a;
    size_t b = a;
    std::string word;
    while (b < text.size() && text[b] != ' ' && text[b] != '\t' && text[b] != '\r' && text[b] != '\n') { char c = text[b++]; word.push_back(c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c); }
    return word == "vanilla";
}

bool vanilla();   // read at the first call, logged once, the same answer for the whole run

} // namespace sh2vr::gameprofile
