"""jumpstore.py: the 240 m jump and back, then the eyes after 10 s, after a far-light-store-only refresh, and after a
blocking-map refresh: which of the two brings the too-bright picture back down. Run from 2026-12-05-right-eye."""
import time
import eyematch as e
from eyematch import sky, ue, vb_sim


def pulse(c, hold=0.6, settle=3.0):
    sky.cmd(c + " 1"); time.sleep(hold); sky.cmd(c + " 0"); time.sleep(settle)


P = ue.pawn(); x0, y0, z0 = ue.loc(P)
vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
ue.setloc(P, x0 + 24000.0, y0, z0 + 20); time.sleep(6.0)
ue.setloc(P, x0, y0, z0 + 20); time.sleep(10.0)
print("10 s after the jump:   %.2f (left %.1f, right %.1f)" % e.match("js-a"), flush=True)
time.sleep(10.0)
print("20 s after the jump:   %.2f (left %.1f, right %.1f)" % e.match("js-b"), flush=True)
pulse("r.Lumen.RadianceCache.ForceFullUpdate")
print("after the store only:  %.2f (left %.1f, right %.1f)" % e.match("js-c"), flush=True)
pulse("r.AOGlobalDistanceFieldForceFullUpdate")
print("after the map too:     %.2f (left %.1f, right %.1f)" % e.match("js-d"), flush=True)
