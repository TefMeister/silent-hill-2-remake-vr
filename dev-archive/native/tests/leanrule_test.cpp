// leanrule_test.cpp -- our own roomscale walk: the free lean, the following, a blocked James (src/leanrule.h; SH2-224). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/leanrule.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

// A little world on one line: the head at `head`, James at `james`, a wall he cannot pass at `wall` (cm).
struct World {
    double head = 0.0, james = 0.0, wall = 1e9, centre = 0.0;   // centre: the room's centre point, in the same cm
    sh2vr::leanrule::State s;
    double view() const { return james + (head - centre); }      // what the picture shows: James plus the head's offset
    void frame(double head_to, double dt = 1.0 / 72.0) {
        const double speed = (head_to > head ? head_to - head : head - head_to) / dt;
        head = head_to;
        const double off = head - centre, len = off < 0 ? -off : off;
        const double share = sh2vr::leanrule::step(s, len, speed, dt);
        const double wanted = share * off;
        double to = james + wanted;
        if (to > wall) to = wall;
        const double moved = to - james;
        james = to;
        centre += sh2vr::leanrule::centre_share(share, wanted < 0 ? -wanted : wanted, moved < 0 ? -moved : moved) * off;
    }
    void glide(double head_to, double cm_s, double dt = 1.0 / 72.0) {   // the head goes there at a steady speed
        const double dir = head_to > head ? 1.0 : -1.0;
        while ((head_to - head) * dir > cm_s * dt) frame(head + dir * cm_s * dt, dt);
        frame(head_to, dt);
    }
    void stand(double seconds, double dt = 1.0 / 72.0) { for (double t = 0.0; t < seconds; t += dt) frame(head, dt); }
};

int main() {
    using namespace sh2vr::leanrule;
    { State s; check(step(s, 10.0, 30.0, 0.014) == 0.0 && !s.following, "a lean of 10 cm: James stands"); }
    { State s; check(step(s, 25.0, 30.0, 0.014) == 0.0 && !s.following, "exactly 25 cm is still a lean"); }
    { State s; const double g = step(s, 26.0, 30.0, 0.014); check(g > 0.0 && g < 1.0 && s.following, "past 25 cm he follows, a step at a time"); }
    { State s; s.following = true; check(step(s, 1.0, 100.0, 0.014) == 1.0, "following a walking head: the whole small offset in one frame"); }
    { State s; check(step(s, 40.0, 0.0, 0.0) == 0.0, "no time gone by: nothing"); }
    check(centre_share(1.0, 10.0, 10.0) == 1.0, "he went all of it: the centre point goes all of it");
    check(centre_share(1.0, 10.0, 0.0) == 0.0, "he could not move: the centre point stays (the desk)");
    check(centre_share(0.5, 10.0, 5.0) == 0.25, "half asked, half of that gone: a quarter");
    check(centre_share(1.0, 10.0, 14.0) == 1.0, "never more than asked");
    check(centre_share(1.0, 0.0, 0.0) == 0.0, "nothing asked: nothing");
    check(agree(40.0, 40.0) && agree(42.0, 40.0) && agree(2.0, 0.0), "the world's offset and the room's are one length");
    check(!agree(80.0, 40.0) && !agree(0.0, 30.0), "twice or none of it: something else moved the view");

    {   // Tefa's desk: lean 40 cm forward, the desk stops James at 5 cm
        World w; w.wall = 5.0;
        w.glide(40.0, 50.0);
        check(w.view() > 39.9 && w.view() < 40.1, "the desk: the view went the whole 40 cm with the head");
        check(w.james <= 5.0 + 1e-9, "the desk: James stayed at the desk");
        w.stand(2.0);
        check(w.view() > 39.9 && w.view() < 40.1, "the desk: holding the lean, the view stays");
        w.glide(0.0, 50.0);
        check(w.view() > -0.1 && w.view() < 0.1, "the desk: back upright, the view is back where it was (no drift)");
        w.stand(1.0);
        check(!w.s.following, "the desk: at rest again, the next lean is free");
    }
    {   // a short lean in the open: nothing of James moves
        World w;
        w.glide(20.0, 40.0); w.stand(1.0); w.glide(0.0, 40.0);
        check(w.james == 0.0 && w.centre == 0.0, "a 20 cm lean and back: James never moved");
    }
    {   // a real step of 60 cm sideways in the open
        World w;
        w.glide(60.0, 80.0);
        w.stand(1.0);
        check(w.james > 59.0 && w.james < 61.0, "a 60 cm step: James came along");
        check(w.view() > 59.9 && w.view() < 60.1, "a 60 cm step: the view is the head's, all the way");
        check(!w.s.following, "a 60 cm step: he stands again after it");
        w.glide(0.0, 80.0); w.stand(1.0);
        check(w.james > -1.0 && w.james < 6.0, "the step back: he comes back (the first 25 cm were a lean)");
        check(w.view() > -0.1 && w.view() < 0.1, "the step back: no drift left in the view");
    }
    {   // the view is never changed by a move of James: every frame of a long walk
        World w; bool smooth = true; double before = 0.0;
        for (int i = 1; i <= 720; ++i) {
            const double to = i * (140.0 / 72.0);
            w.frame(to);
            if (w.view() < to - 1e-6 || w.view() > to + 1e-6) smooth = false;
            before = to;
        }
        check(smooth, "walking 10 s at 140 cm/s: the view is the head at every frame");
        check(before - w.james < 2.0, "walking 10 s: James is never left behind by more than a frame's step");
    }
    {   // a fast head: he catches up at the head's speed and a half
        World w;
        w.glide(100.0, 300.0);
        w.stand(0.5);
        check(w.james > 99.0, "a lunge of 1 m at 3 m/s: he is under the head half a second later");
    }
    std::printf("leanrule: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
