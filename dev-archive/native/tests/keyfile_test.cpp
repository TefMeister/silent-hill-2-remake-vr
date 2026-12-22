// keyfile_test.cpp -- the switch files' text, read and rewritten one key at a time (src/keyfile_text.h; SH2-105).
// Run by tests/run.sh. No game, no file.
#include <cstdio>
#include <string>

#include "../src/keyfile_text.h"

using namespace sh2vr::keyfile_text;

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    // a key that is not there: the fallback stays, and the answer says so
    { double v[3] = {22, 8, 0.2}; Found f = read("probe 5\n", "headanchor", v, 3);
      check(!f.there && v[0] == 22 && v[1] == 8 && v[2] == 0.2, "missing key keeps the fallback"); }
    // an ON line, with CRLF and tabs
    { double v[3] = {0, 0, 0}; Found f = read("probe 5\r\nheadanchor\t30 10 0.5\r\n", "headanchor", v, 3);
      check(f.there && !f.off && f.count == 3 && v[0] == 30 && v[1] == 10 && v[2] == 0.5, "an ON line is read"); }
    // an OFF line keeps its numbers
    { double v[3] = {0, 0, 0}; Found f = read("#headanchor 25 6 0.3\n", "headanchor", v, 3);
      check(f.there && f.off && v[0] == 25 && v[2] == 0.3, "an OFF line is read as off, with its numbers"); }
    // ON wins over OFF, whichever comes first
    { double v[1] = {0}; Found f = read("#stretch 10\nstretch 30\n", "stretch", v, 1);
      check(f.there && !f.off && v[0] == 30, "ON wins over OFF"); }
    // of two ON lines the last wins, and a short last line takes the fallback, not the earlier line's numbers
    { double v[3] = {1, 2, 3}; Found f = read("jacket 0.5 0.6 4\njacket 0.9\n", "jacket", v, 3);
      check(f.there && f.count == 1 && v[0] == 0.9 && v[1] == 2 && v[2] == 3, "the last ON line wins"); }
    // a key that only starts the same is another key
    { double v[1] = {7}; Found f = read("stretchy 30\n", "stretch", v, 1);
      check(!f.there && v[0] == 7, "a longer word is another key"); }
    // a short line: the numbers it lacks stay the fallback
    { double v[3] = {1, 2, 3}; Found f = read("jacket 0.5\n", "jacket", v, 3);
      check(f.there && f.count == 1 && v[0] == 0.5 && v[1] == 2 && v[2] == 3, "a short line keeps the fallback for the rest"); }

    // writing: the line keeps its place, the others stay as they are
    { const double v[3] = {24, 8, 0.2};
      std::string t = write("probe 5\nheadanchor 22 8 0.2\n# a note\nstretch 30\n", "headanchor", v, 3, false);
      check(t == "probe 5\nheadanchor 24 8 0.2\n# a note\nstretch 30\n", "a set rewrites only its own line"); }
    // switching off keeps the numbers; switching on again gives the same file back
    { const double v[3] = {22, 8, 0.2};
      const std::string on = "headanchor 22 8 0.2\nstretch 30\n";
      std::string off = write(on, "headanchor", v, 3, true);
      check(off == "#headanchor 22 8 0.2\nstretch 30\n", "off is the same line behind a #");
      check(write(off, "headanchor", v, 3, false) == on, "off and on again leaves the file as it was"); }
    // a new key goes to the end; an empty file becomes one line
    { const double v[1] = {30};
      check(write("probe 5\n", "stretch", v, 1, false) == "probe 5\nstretch 30\n", "a new key is added at the end");
      check(write("", "stretch", v, 1, false) == "stretch 30\n", "an empty file becomes one line"); }
    // two lines of one key become one
    { const double v[1] = {12};
      check(write("#stretch 10\nprobe 5\nstretch 30\n", "stretch", v, 1, false) == "stretch 12\nprobe 5\n", "a second line of the same key is dropped"); }
    // numbers: two decimals, no tail, no minus zero
    check(number(22.0) == "22" && number(0.2) == "0.2" && number(-35.0) == "-35" && number(7.456) == "7.46" && number(-0.001) == "0", "numbers are written short");
    // a set and a read give the number back
    { const double v[3] = {21.5, -3.25, 0.15}; double r[3] = {0, 0, 0};
      Found f = read(write("", "headanchor", v, 3, false), "headanchor", r, 3);
      check(f.count == 3 && r[0] == 21.5 && r[1] == -3.25 && r[2] == 0.15, "what is written reads back"); }

    std::printf("keyfile: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
