"""base.py [n]: unpause if needed, then n base readings of the frame time (measure.ms), with James's place."""
import os, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-09f-first-person", "2026-12-10d-less-to-draw"): sys.path.insert(0, os.path.join(R, d))
import pressrun as p, unpause, measure
if unpause.paused():
    for a in unpause.menu(): p.ue.call(a, "ReturnToGame")
    time.sleep(1)
print("paused:", unpause.paused(), "James at", p.ue.loc(p.ue.pawn()), flush=True)
for i in range(int(sys.argv[1]) if len(sys.argv) > 1 else 2):
    print("base %d: %.2f ms" % (i + 1, measure.ms()), flush=True)
