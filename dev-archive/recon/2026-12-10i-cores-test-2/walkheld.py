"""walkheld.py: the worker way HELD while James walks (the stick, 2 s a step: forward, right, back, left, twice) and
the flat window is watched (wincap). Says where he went, loud-pixel pictures, crash / pause / health. Game's bytes back."""
import os, sys, time
import ab, wincap
p, g, m = ab.p, ab.g, ab.m; ue = p.ue
c = wincap.Cap(); pos0 = p.log_len(); ab.clean(); a = ue.loc(ue.pawn()); g.poke(ab.RVA, ab.NEW); bad = 0
try:
    for i, (sx, sy) in enumerate([(0, 1), (1, 0), (0, -1), (-1, 0)] * 2):
        ue.post("/api/input/gamepad", {"leftStick": {"x": sx, "y": sy}, "duration": 2.0})
        rows = wincap.stretch(c, 4, "walk"); bad += sum(1 for x in rows if x[1] + x[2] > 20)
        if not p.running(p.EXE): sys.exit("THE GAME IS GONE at step %d" % i)
        if m.box_up() or ab.unpause.paused(): ab.clean(); print("  (pad box or pause at step %d: cleared)" % i, flush=True)
    b = ue.loc(ue.pawn()); m.check(p.log_from(pos0))
    print("WALKED with the worker way: from %s to %s, game up, pictures with loud pixels %d" % ([round(x) for x in a], [round(x) for x in b], bad))
finally:
    if p.running(p.EXE): g.poke(ab.RVA, ab.OLD)
