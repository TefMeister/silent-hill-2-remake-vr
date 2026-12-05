"""series.py <seconds> <name=value[,name=value...]> : at the spot2 place, set the settings, read both eyes every 3 s for
   <seconds>, put the settings back and read for 12 s more. For things that settle slowly (the exposure)."""
import sys, time
import spot2
from spot2 import sky, vb_sim, ue


def row(tag):
    r = spot2.look("series-" + tag)
    print("  %-14s " % tag + "   ".join("%s L %5.1f R %5.1f (%.2f)" % (n, l, rr, rr / max(l, 0.1)) for n, l, rr in r), flush=True)


secs = float(sys.argv[1]); sets = [x.split("=") for x in sys.argv[2].split(",")]
if not spot2.at_spot():
    ue.setloc(ue.pawn(), *spot2.SPOT); time.sleep(6.0)
vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
old = {name: sky.cvar(name) for name, _ in sets}
row("before")
for name, v in sets: sky.cmd("%s %s" % (name, v))
t0 = time.time(); s = 1.0
while s <= secs:
    time.sleep(max(0.0, t0 + s - time.time())); row("%3.0f s on" % s); s += 3.0
for name, v in sets: sky.cmd("%s %g" % (name, old[name]))
t0 = time.time()
for s in (1, 4, 8, 12):
    time.sleep(max(0.0, t0 + s - time.time())); row("%3.0f s back" % s)
