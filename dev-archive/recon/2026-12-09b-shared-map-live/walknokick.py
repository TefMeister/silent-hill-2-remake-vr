"""walknokick.py LEGS STEPS METRES: James moved STEPS x METRES along +X and back again, LEGS times, a step every 1.5 s
(a run's pace), with NO refresh of anything; the eyes' match number at the far end and back home each leg."""
import sys, time
import eyematch as e
from eyematch import ue, vb_sim

legs, steps, metres = int(sys.argv[1]), int(sys.argv[2]), float(sys.argv[3])
P = ue.pawn(); x0, y0, z0 = ue.loc(P)
vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
print("home:            %.2f (left %.1f, right %.1f)" % e.match("wk-home"), flush=True)
done = 0.0
try:
    for leg in range(1, legs + 1):
        for i in list(range(1, steps + 1)) + list(range(steps - 1, -1, -1)):
            ue.setloc(P, x0 + metres * 100 * i, y0, z0 + 20); time.sleep(1.5); done += metres
            if i == steps:
                time.sleep(2.0); print("leg %d far end:  %.2f (left %.1f, right %.1f)" % ((leg,) + e.match("wk-far%d" % leg)), flush=True)
        time.sleep(3.0)
        print("leg %d home (%3.0f m so far): %.2f (left %.1f, right %.1f)" % ((leg, done) + e.match("wk-home%d" % leg)), flush=True)
finally:
    ue.setloc(P, x0, y0, z0 + 20)
