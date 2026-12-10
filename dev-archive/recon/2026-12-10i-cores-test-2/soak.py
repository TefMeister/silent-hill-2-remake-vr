"""soak.py <minutes>: the worker way HELD, the flat window watched all the time (wincap's loud-pixel count), every
30 s: is the game up, paused, the pad box (cleared, counted), health. Ends on the game's own bytes unless --leave."""
import os, sys, time
import ab, wincap
p, g, m = ab.p, ab.g, ab.m
mins = float(sys.argv[1]); c = wincap.Cap(); boxes = bad = 0; t0 = time.time(); pos0 = p.log_len()
g.poke(ab.RVA, ab.NEW); print("worker way in at", time.strftime("%H:%M:%S"), flush=True)
try:
    while time.time() - t0 < mins * 60:
        rows = wincap.stretch(c, 30, "soak"); bad += sum(1 for x in rows if x[1] + x[2] > 20)
        if not p.running(p.EXE): print("THE GAME IS GONE at %.0f s" % (time.time() - t0)); sys.exit(3)
        if m.box_up() or ab.unpause.paused(): boxes += 1; ab.clean(); print("  (pad box or pause at %.0f s: cleared)" % (time.time() - t0), flush=True)
        m.check(p.log_from(pos0))
    print("HELD %.1f min: game up, pictures with loud pixels %d, pad box / pause %d time(s), bytes %s" % ((time.time() - t0) / 60, bad, boxes, g.read(ab.RVA, 3).hex()))
finally:
    if "--leave" not in sys.argv and p.running(p.EXE): g.poke(ab.RVA, ab.OLD)
