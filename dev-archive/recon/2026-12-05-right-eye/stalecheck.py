"""stalecheck.py <test> [<test> ...]: does a setting stop the two eyes' stores going stale after a big jump?
   A test is `base` or name=value[,name=value...]. For each: the settings on; James 240 m away for 6 s and back (the
   move that leaves the left eye's far-light store dark and the right eye's blocking map empty, 2026-12-05); 10 s to
   heal by itself; the eyes' match number (eyematch.py: ~1.0 = agree) and each eye's brightness; the settings back; then
   the cure (the blocking map refreshed, then the far-light store) and the number again, so every test starts level.
   Run it standing at the spot2 place (python spot2.py base moves James there)."""
import sys, time
import eyematch as e
from eyematch import sky, ue, vb_sim

FAR = 24000.0


def cure():
    sky.cmd("r.AOGlobalDistanceFieldForceFullUpdate 1"); time.sleep(0.6); sky.cmd("r.AOGlobalDistanceFieldForceFullUpdate 0")
    time.sleep(1.0)
    sky.cmd("r.Lumen.RadianceCache.ForceFullUpdate 1"); time.sleep(0.6); sky.cmd("r.Lumen.RadianceCache.ForceFullUpdate 0")
    time.sleep(3.0)


if __name__ == "__main__":
    P = ue.pawn(); x0, y0, z0 = ue.loc(P)
    vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
    for t in sys.argv[1:]:
        sets = [] if t == "base" else [x.split("=") for x in t.split(",")]
        old = {name: sky.cvar(name) for name, _ in sets}
        for name, v in sets: sky.cmd("%s %s" % (name, v))
        time.sleep(1.0)
        ue.setloc(P, x0 + FAR, y0, z0 + 20); time.sleep(6.0)
        ue.setloc(P, x0, y0, z0 + 20); time.sleep(10.0)
        m = e.match("stale-" + t.replace("=", "_").replace(",", "+").replace(".", "_"))
        for name, v in sets: sky.cmd("%s %g" % (name, old[name]))
        cure(); c = e.match("stale-cured")
        print("%-64s after the jump: right/left %5.2f (left %5.1f, right %5.1f)   after the cure %.2f (left %5.1f, right %5.1f)"
              % (t, m[0], m[1], m[2], c[0], c[1], c[2]), flush=True)
