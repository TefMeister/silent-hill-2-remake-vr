// choices_test.cpp -- the player's choices as text (src/choices_text.h). Built and run by native/tests/run.sh.
#include <cstdio>
#include "../src/choices_text.h"
using namespace choices_text;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL: %s\n", what); ++fails; } }
int main() {
    Choices d;
    check(!d.vanilla && d.strength == 3 && !d.ofxr && !d.afw && !d.cheeky, "the defaults: nightmare, beefy, no extras");
    check(parse(L"") == d, "an empty file = the defaults");
    Choices c; c.vanilla = true; c.strength = 0; c.ofxr = true; c.afw = true; c.cheeky = true;
    check(parse(format(c)) == c, "what is written is read back the same");
    check(parse(format(d)) == d, "the defaults too");
    check(parse(L"mode=Vanilla\r\nstrength = Mid-Tier\r\nofxr=ON\r\nafw=yes\r\ncheeky=1\r\n") == Choices{true, 1, true, true, true}, "capitals, spaces, Windows line ends");
    check(parse(L"strength=ultra\nmode=creative\n") == d, "unknown values leave the defaults");
    check(parse(L"# mode=vanilla\n") == d, "a commented line is not a choice");
    check(parse(L"\xFEFFmode=vanilla\n").vanilla, "a byte-order mark in front");
    check(strength_index(L"weak") == 0 && strength_index(L"mid") == 1 && strength_index(L"midtier") == 1 && strength_index(L"MAX") == 4 && strength_index(L"godlike") == -1, "the five names");
    check(profile_switch_text(true).rfind(L"vanilla\n", 0) == 0 && profile_switch_text(false).rfind(L"nightmare\n", 0) == 0, "the mod's switch file starts with the one word it reads");
    std::printf(fails ? "%d of %d FAILED\n" : "choices: %d checks passed\n", fails ? fails : checks, checks);
    return fails ? 1 : 0;
}
