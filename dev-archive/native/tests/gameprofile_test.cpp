// gameprofile_test.cpp -- the one switch's text (gameprofile.h). built and run by tests/run.sh
#include <cstdio>
#include "../src/gameprofile.h"
using sh2vr::gameprofile::parse_vanilla;
static int fails = 0;
static void check(bool got, bool want, const char* what) { if (got != want) { std::printf("FAIL: %s\n", what); ++fails; } }
int main() {
    check(parse_vanilla("vanilla"), true, "vanilla");
    check(parse_vanilla("Vanilla\r\n"), true, "capital and a line end");
    check(parse_vanilla("\xEF\xBB\xBF  vanilla  # the game as it was made"), true, "a byte-order mark, spaces, a comment after");
    check(parse_vanilla("nightmare"), false, "nightmare");
    check(parse_vanilla(""), false, "empty = the default (nightmare)");
    check(parse_vanilla("vanillaish"), false, "another word");
    check(parse_vanilla("not vanilla"), false, "the FIRST word decides");
    std::printf(fails ? "%d FAILED\n" : "gameprofile: 7 checks passed\n", fails);
    return fails ? 1 : 0;
}
