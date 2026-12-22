// keyfile_text.h -- the text of a "key value value ..." switch file (sh2vr_arms.txt, sh2vr_holsters.txt), read and
// rewritten one key at a time (2026-12-22, SH2-105: the MCP Game Bridge's values are numbers in these files).
// Pure text in, text out: no file, no game, so tests/keyfile_test.cpp can prove it.
//   a line is  `key n1 n2 ...`      the key is ON with these numbers
//           or `#key n1 n2 ...`     the key is OFF but its numbers are remembered (the files' readers skip a line whose
//                                   first word they do not know, so `#headanchor 22 8 0.2` reads as no head anchor)
// Every other line (other keys, notes, blank lines) is kept as it is, in its place.
#pragma once

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace sh2vr::keyfile_text {

struct Found { bool there = false, off = false; int count = 0; };   // was the key's line there, is it switched off, how many numbers it had

inline std::vector<std::string> lines_of(const std::string& text) {
    std::vector<std::string> out;
    size_t at = 0;
    while (at < text.size()) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(at, end - at);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(line);
        at = end + 1;
    }
    return out;
}

// the first word of a line and where the rest starts; false for a blank line
inline bool first_word(const std::string& line, std::string& word, size_t& rest) {
    size_t a = line.find_first_not_of(" \t");
    if (a == std::string::npos) return false;
    size_t b = line.find_first_of(" \t", a);
    if (b == std::string::npos) b = line.size();
    word = line.substr(a, b - a);
    rest = b;
    return true;
}

// 0 = not this key's line, 1 = `key ...`, 2 = `#key ...`
inline int which(const std::string& line, const std::string& key, size_t& rest) {
    std::string w;
    if (!first_word(line, w, rest)) return 0;
    if (w == key) return 1;
    if (w == "#" + key) return 2;
    return 0;
}

// The key's numbers into out[0..n): a number the line does not give keeps what out already held (the caller's
// fallback). The ON line wins over an OFF one when a file has both; of two ON lines the LAST wins, as in the files'
// own readers (arms.cpp takes each line as it comes, so a later one overwrites).
inline Found read(const std::string& text, const std::string& key, double* out, int n) {
    Found f;
    double first[16];
    for (int i = 0; i < n && i < 16; ++i) first[i] = out[i];
    for (int pass = 1; pass <= 2 && !f.there; ++pass) {
        for (const std::string& line : lines_of(text)) {
            size_t rest = 0;
            if (which(line, key, rest) != pass) continue;
            for (int i = 0; i < n && i < 16; ++i) out[i] = first[i];   // a later line starts from the fallback again
            f.there = true; f.off = pass == 2; f.count = 0;
            const char* p = line.c_str() + rest;
            for (int i = 0; i < n; ++i) {
                char* end = nullptr;
                const double v = std::strtod(p, &end);
                if (end == p || !std::isfinite(v)) break;
                out[i] = v; p = end; ++f.count;
            }
        }
    }
    return f;
}

inline std::string number(double v) {   // two decimals at most, no trailing zeros, never "-0"
    v = std::round(v * 100.0) / 100.0;
    if (v == 0.0) v = 0.0;
    char s[40];
    std::snprintf(s, sizeof s, "%.2f", v);
    std::string t = s;
    while (!t.empty() && t.back() == '0') t.pop_back();
    if (!t.empty() && t.back() == '.') t.pop_back();
    return t == "-0" ? "0" : t;
}

// The text with the key's line set to these numbers, ON or OFF. The line keeps its place; a second line of the same
// key is dropped (one truth per key); a key the text did not have is added at the end.
inline std::string write(const std::string& text, const std::string& key, const double* v, int n, bool off) {
    std::string made = (off ? "#" : "") + key;
    for (int i = 0; i < n; ++i) made += " " + number(v[i]);
    std::string out;
    bool placed = false;
    for (const std::string& line : lines_of(text)) {
        size_t rest = 0;
        if (which(line, key, rest) != 0) {
            if (placed) continue;
            out += made + "\n"; placed = true;
        } else out += line + "\n";
    }
    if (!placed) out += made + "\n";
    return out;
}

} // namespace sh2vr::keyfile_text
