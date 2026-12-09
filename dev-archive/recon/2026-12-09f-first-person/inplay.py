"""inplay.py: after Enter on a save: wait for James, Enter through the press screen until the plugin says the load
screen went away, unpause if paused, say where James is."""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen"))
import pressrun as p
if not p.until(lambda: p.pawn() is not None, 120, 1.0): print("no pawn"); sys.exit(1)
t = time.time(); pos = max(0, p.log_len() - 4000)
while time.time() - t < 90 and "load screen went away after" not in p.log_from(pos): p.key("enter", 1.5)
time.sleep(3)
import unpause
if unpause.paused():
    for a in unpause.menu(): p.ue.call(a, "ReturnToGame")
    time.sleep(1)
print("in play %.0f s after the pawn; paused: %s; James at %s" % (time.time() - t, unpause.paused(), p.ue.loc(p.ue.pawn())))
