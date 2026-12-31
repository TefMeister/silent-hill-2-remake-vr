// wakerule_test.cpp -- what wakes a placed enemy (src/wakerule.h; SH2-149 steps 4 and 5): each word alone, and that nothing else does.
// The room's real numbers: PL-001 the mannequin at its place, PL-002 the gun on the desk, James's head 165 above a floor at 14.
#include <cstdio>
#include <string>

#include "../src/wakerule.h"

using namespace sh2vr::places;
using wake::Count; using wake::Seen;

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

static List list_of(const char* words) {
    return parse(std::string("id=PL-001 what=enemy kind=mannequin where=-10055,30815,106 wake=") + words + "\nid=PL-002 what=item kind=handgun where=-10050,30670,91\n");
}
static Seen at(double x, double y) { Seen s; s.head[0] = x; s.head[1] = y; s.head[2] = 179; s.me[0] = -10055; s.me[1] = 30815; s.me[2] = 106; s.health = 200; return s; }
static void look_at(Seen& s, double x, double y, double z) {
    const double d[3] = {x - s.head[0], y - s.head[1], z - s.head[2]}, n = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    for (int i = 0; i < 3; ++i) s.fwd[i] = d[i] / n;
}
static std::string once(const List& l, const Seen& s) { Count c; return wake::check(*l.find("PL-001"), l, s, 0.1, c); }

int main() {
    {   // near the gun: the head, or a hand that reaches for it; the mannequin's own distance does not matter
        const List l = list_of("near:PL-002:150");
        check(once(l, at(-9965, 30240)).empty(), "at the gap: asleep");
        check(once(l, at(-9985, 30540)).empty(), "head 158 cm through the air from the gun: asleep");
        check(once(l, at(-9985, 30590)).find("NEAR PL-002: the head") == 0, "head within 150 cm: the wake names the gun and the head");
        Seen s = at(-9965, 30520);
        check(once(l, s).empty(), "a step further back: asleep");
        s.hand[1][0] = -10000; s.hand[1][1] = 30580; s.hand[1][2] = 110;
        check(once(l, s).empty(), "a hand that is not there (no controller) does not count");
        s.hand_ok[1] = true;
        check(once(l, s).find("the right hand") != std::string::npos, "the right hand reaching for it wakes it");
        check(once(l, at(-10055, 30900)).empty() == (wake::air_cm(at(-10055, 30900).head, l.find("PL-002")->where) > 150), "beside the mannequin only the gun's distance counts");
    }
    {   // its own attack radius: flat over the floor, the same floor only
        const List l = list_of("close:100");
        check(once(l, at(-10055, 30705)).empty(), "110 cm away: hidden");
        check(once(l, at(-10055, 30720)).find("CLOSE: the head 95 cm") == 0, "95 cm away: it attacks, though the head is higher than its middle");
        Seen s = at(-10055, 30800); s.head[2] = 480;
        check(once(l, s).empty(), "on the floor above it: hidden");
        check(once(l, at(-10050, 30670)).empty(), "at the gun (145 cm from it): hidden with this word alone");
    }
    {   // looked at: added up, looking away only stops the count, a wall between stops it too
        const List l = list_of("look:2.5");
        const Place& p = *l.find("PL-001");
        Seen s = at(-9985, 30500);
        look_at(s, -10055, 30815, 136); s.clear = true;
        Count c; int n = 0;
        while (n < 100 && wake::check(p, l, s, 0.1, c).empty()) ++n;
        check(n >= 23 && n <= 25, "2.5 s of looking wakes it");
        c = Count{};
        for (int i = 0; i < 20; ++i) check(wake::check(p, l, s, 0.1, c).empty(), "2 s: not yet");
        Seen away = s; look_at(away, -9900, 30200, 136);
        for (int i = 0; i < 50; ++i) wake::check(p, l, away, 0.1, c);
        check(c.look_s > 1.9 && c.look_s < 2.1, "looking away for 5 s: the count stands still, it is not lost");
        Seen wall = s; wall.clear = false;
        for (int i = 0; i < 50; ++i) wake::check(p, l, wall, 0.1, c);
        check(c.look_s > 1.9 && c.look_s < 2.1, "something in between: no count");
        n = 0; while (n < 100 && wake::check(p, l, s, 0.1, c).empty()) ++n;
        check(n <= 6, "half a second more wakes it");
        Seen edge = s; look_at(edge, -10055 + 110, 30815, 136);   // about 19 degrees off
        check(!wake::wants_line(p, edge) && wake::wants_line(p, s), "the line is only asked for while the angle is right");
        const List narrow = list_of("look:2.5:5");
        look_at(edge, -10055 + 45, 30815, 136);                   // about 8 degrees off
        check(wake::wants_line(p, edge) && !wake::wants_line(*narrow.find("PL-001"), edge), "a narrower angle on the line rules");
    }
    {   // hurt: below the highest health it had; a reading that failed is nothing
        const List l = list_of("hurt");
        const Place& p = *l.find("PL-001");
        Count c; Seen s = at(-9965, 30240);
        check(wake::check(p, l, s, 0.1, c).empty(), "whole: asleep");
        s.health = -1; check(wake::check(p, l, s, 0.1, c).empty(), "health not readable: asleep");
        s.health = 199.8; check(wake::check(p, l, s, 0.1, c).empty(), "a rounding: asleep");
        s.health = 170; check(wake::check(p, l, s, 0.1, c).find("HURT: its health 170, it had 200") == 0, "a hit wakes it");
    }
    {   // no wake word at all; and the design's whole line: the first to happen
        const List l = parse("id=PL-001 what=enemy kind=mannequin where=-10055,30815,106\n");
        Seen s = at(-10055, 30800); s.health = 1; s.clear = true; look_at(s, -10055, 30815, 136);
        Count c; c.health = 200;
        for (int i = 0; i < 100; ++i) check(wake::check(l.places[0], l, s, 0.1, c).empty(), "a line without a wake word never wakes");
        const List all = list_of("near:PL-002:150,look:2.5,hurt,close:100");
        check(once(all, at(-10050, 30640)).find("NEAR PL-002") == 0, "the design's line at the desk: near the gun comes first");
    }
    {   // b227: the look counts only from near (Tefa, b226: woken from 7 m, "not hiding", long before he was at the gun)
        const List l = list_of("look:2.5:15:250");
        Seen far = at(-9965, 30240); far.clear = true; look_at(far, -10055, 30815, 136);
        Count c; std::string why;
        check(!wake::wants_line(*l.find("PL-001"), far), "from 6 m the line to it is not even asked for");
        for (int i = 0; i < 100 && why.empty(); ++i) why = wake::check(*l.find("PL-001"), l, far, 0.1, c);
        check(why.empty() && c.look_s == 0.0, "looked at from 6 m for ten seconds: it stays hidden, nothing is counted");
        Seen near = at(-10000, 30640); near.clear = true; look_at(near, -10055, 30815, 136);
        check(wake::wants_line(*l.find("PL-001"), near), "from 2 m the line is asked for");
        int looks = 0;
        for (; looks < 100 && why.empty(); ++looks) why = wake::check(*l.find("PL-001"), l, near, 0.1, c);
        check(why.find("LOOKED AT") == 0 && looks >= 25 && looks <= 26, "looked at from 2 m for 2.5 s: it wakes");
    }
    std::printf("wakerule: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
