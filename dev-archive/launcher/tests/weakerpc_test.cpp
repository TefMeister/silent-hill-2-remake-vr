// weakerpc_test.cpp -- the words and numbers of the launcher's weaker-PC setting (src/weakerpc_text.h), SH2-070.
// bash dev-archive/native/tests/run.sh runs it.
#include <cstdio>

#include "../src/weakerpc_text.h"

namespace {
int g_fail = 0;
void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); if (!ok) ++g_fail; }
}  // namespace

int main() {
    using namespace weakerpc_text;
    check(parse_choice(L"on") == true && parse_choice(L"ON\r\n") == true && parse_choice(L" yes ") == true && parse_choice(L"1") == true, "on, in the ways it may be typed or remembered");
    check(parse_choice(L"off") == false && parse_choice(L"Off\n") == false && parse_choice(L"no") == false && parse_choice(L"0") == false, "off, the same");
    check(!parse_choice(L"").has_value() && !parse_choice(L"maybe").has_value() && !parse_choice(L"2").has_value(), "nothing, a wrong word or a level number is no choice");
    check(switch_text(true) == L"2\n" && switch_text(false) == L"1\n", "the plugin's switch file: 2 for the weaker PC, 1 for the full picture");
    check(parse_choice(remembered_text(true)) == true && parse_choice(remembered_text(false)) == false, "what is remembered reads back as chosen");
    check(switch_agrees(L"2\r\n", true) && switch_agrees(L"1", false), "a switch file that already agrees is left alone");
    check(!switch_agrees(L"", true) && !switch_agrees(L"3\n", true) && !switch_agrees(L"2", false) && !switch_agrees(L"0", false), "no file, a test level or the other choice does not agree");
    std::printf("%s\n", g_fail ? "weakerpc_test: FAILED" : "weakerpc_test: all passed");
    return g_fail ? 1 : 0;
}
