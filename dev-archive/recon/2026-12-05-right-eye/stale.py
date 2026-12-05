"""stale.py [name=value ...]: does the right eye's far-light store (Lumen's radiance cache) fall behind again?
   Makes the fault on purpose: the bounce light off for 3 s and on again (both eyes' stores are dropped and made anew),
   then the map board's brightness in each eye every 3 s for 15 s. Settings named on the command line are set BEFORE
   the off/on and put back at the end: a setting that keeps the right eye level with the left is a cure candidate.
   Ends with one forced full refresh (r.Lumen.RadianceCache.ForceFullUpdate 1 for 2 s) so the game is left level."""
import sys, time
import eyes
from eyes import sky, vb_sim


def row(tag):
    ml, mr = eyes.pair("stale-" + tag, eyes.MAP)
    print("  %-22s map L %5.1f R %5.1f (R/L %.2f)" % (tag, ml, mr, mr / max(ml, 0.1)), flush=True)


sets = [x.split("=") for x in sys.argv[1:]]
old = {name: sky.cvar(name) for name, _ in sets}
vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
print("test: %s" % (" ".join(sys.argv[1:]) or "the game as it is"), flush=True)
for name, v in sets: sky.cmd("%s %s" % (name, v))
time.sleep(1.0); row("before")
sky.cmd("r.Lumen.DiffuseIndirect.Allow 0"); time.sleep(3.0)
sky.cmd("r.Lumen.DiffuseIndirect.Allow 1")
t0 = time.time()
for s in (1, 3, 6, 9, 12, 15):
    time.sleep(max(0.0, t0 + s - time.time())); row("%2d s after" % s)
for name, v in sets: sky.cmd("%s %g" % (name, old[name]))
time.sleep(3.0); row("settings back, +3 s")
sky.cmd("r.Lumen.RadianceCache.ForceFullUpdate 1"); time.sleep(2.0); sky.cmd("r.Lumen.RadianceCache.ForceFullUpdate 0")
time.sleep(1.5); row("after a full refresh")
