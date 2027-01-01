// Placing.cs -- Gameworld Blueprint: putting a mark somewhere without it sinking into things. [ID SH2-185]
// Tefa, 2027-01-01: "has collision so i cannot place a med box half way inside the tabletop, that would really make it precice
// so you don't have to guess later on if anything is floating above a table by choice or sunken and clips through by accident".
// The rule: a mark with STOP on is only ever left at a place where its block is free of every shown solid block and every
// other mark. A move that would sink it in goes as far as it can and stops at the surface (found by halving, to a fraction of
// a millimetre). DROP lowers it until it stands on what is below. With STOP off nothing is checked, and the list says so.
// Pure rules on blocks: no window, no drawing (the self test runs them with no picture).
using System;

static class Placing {
    static string Hits(View v, Mark m) { return v.Blocked(m.Box, m, m.Target); }

    // move the mark toward `to`; with STOP on it ends at the last free place on the way. Returns what stopped it, or null.
    public static string MoveTo(View v, Mark m, V3 to) {
        if (!m.Stop) { m.Where = to; return null; }
        V3 from = m.Where;
        m.Where = to;
        string hit = Hits(v, m);
        if (hit == null) return null;
        m.Where = from;
        if (Hits(v, m) != null) { m.Where = to; return Hits(v, m) == null ? null : "it already sits in " + hit + ": press DROP or PUT IT WHERE I LOOK"; }   // it started sunk in (an older mark): let it move
        double lo = 0, hi = 1;
        for (int i = 0; i < 24; i++) {
            double mid = (lo + hi) / 2;
            m.Where = from + (to - from) * mid;
            if (Hits(v, m) == null) lo = mid; else hi = mid;
        }
        m.Where = from + (to - from) * lo;
        return hit;
    }

    // lower the mark until it stands on what is below; returns words for the status line
    public static string Drop(View v, Mark m) {
        if (Hits(v, m) != null) return "it sits in something: lift it first";
        V3 start = m.Where;
        double step = 2.0, fell = 0;
        string on = null;
        while (fell < Rules.DROP_MAX_CM) {
            m.Where = start - new V3(0, 0, fell + step);
            on = Hits(v, m);
            if (on != null) break;
            fell += step;
        }
        if (on == null) { m.Where = start; return "nothing below it within " + Rules.DROP_MAX_CM.ToString("0") + " cm"; }
        double lo = fell, hi = fell + step;
        for (int i = 0; i < 20; i++) {
            double mid = (lo + hi) / 2;
            m.Where = start - new V3(0, 0, mid);
            if (Hits(v, m) == null) lo = mid; else hi = mid;
        }
        m.Where = start - new V3(0, 0, lo);
        return "stands on " + on;
    }

    // lift the mark out of what it sits in, at most `max` cm; false = still in something (its place is put back)
    public static bool LiftFree(View v, Mark m, double max) {
        V3 start = m.Where;
        for (double up = 0; up <= max; up += Rules.LIFT_STEP_CM) {
            m.Where = start + new V3(0, 0, up);
            if (Hits(v, m) == null) return true;
        }
        m.Where = start;
        return false;
    }

    // put the mark on the spot a line of sight met: standing on it, out of the wall it may have met, then dropped
    public static string PutAt(View v, Mark m, V3 spot, V3 sight) {
        m.Where = spot + new V3(0, 0, m.Box.Reach(new V3(0, 0, 1)) + 0.05);
        if (!m.Stop) return "put there (stop is off: nothing was checked)";
        if (!LiftFree(v, m, 60)) {
            var back = new V3(-sight.X, -sight.Y, 0);
            bool free = false;
            if (back.Len > 0.05) {
                back = back.Unit;
                V3 start = m.Where;
                for (double d = 1; d <= Rules.PULL_BACK_MAX_CM && !free; d += 1) { m.Where = start + back * d; free = Hits(v, m) == null; }
                if (!free) m.Where = start;
            }
            if (!free && !LiftFree(v, m, Rules.LIFT_MAX_CM)) return "no free room there: it sits in " + Hits(v, m) + " (untick STOPS ON THINGS to leave it so on purpose)";
        }
        return Drop(v, m);
    }

    // a change of turn or size: taken if the block is still free, or free after a small lift (then dropped); else taken back
    public static string Reshape(View v, Mark m, Mark before) {
        if (!m.Stop || Hits(v, m) == null) return null;
        if (LiftFree(v, m, 60)) { Drop(v, m); return null; }
        string hit = Hits(v, m);
        m.Yaw = before.Yaw; m.Pitch = before.Pitch; m.Roll = before.Roll; m.Size = before.Size; m.Where = before.Where;
        return hit;
    }
}
