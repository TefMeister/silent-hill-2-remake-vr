"""townround.py: the town start, the pretend headset: (1) A/B/A of the worker way, 3 rounds; (2) threads2 each way;
(3) the worker way held 10 min with a walk outdoors every minute (the stick, 3 s forward, 3 s back), the flat window
watched, health watched. Every reading clean of pauses and the pad box (ab.py). Ends on the game's own bytes."""
import os, subprocess, sys, time
import ab, wincap
p, g, m = ab.p, ab.g, ab.m; ue = p.ue
H = os.path.dirname(os.path.abspath(__file__)); T = os.path.join(H, "..", "..", "tools", "optimiser", "threads2.ps1")
def threads(tag):
    ab.clean(); o = subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", T], capture_output=True, text=True).stdout.splitlines()
    print("== threads, %s (paused after: %s)" % (tag, ab.unpause.paused())); print("\n".join(l for l in o[:9] if l.strip() and "----" not in l), flush=True)
pos0 = p.log_len()
try:
    print("James at", [round(x) for x in ue.loc(ue.pawn())], flush=True)
    sys.argv = ["ab.py", "3"]; ab.main()
    g.poke(ab.RVA, ab.OLD); time.sleep(4); threads("the game's own way")
    g.poke(ab.RVA, ab.NEW); time.sleep(4); threads("the worker way")
    c = wincap.Cap(); t0 = time.time(); bad = boxes = 0; k = 0
    while time.time() - t0 < 600:
        if k % 2 == 0: ue.post("/api/input/gamepad", {"leftStick": {"x": 0, "y": 1 if (k // 2) % 2 == 0 else -1}, "duration": 3.0})
        rows = wincap.stretch(c, 30, "town"); bad += sum(1 for x in rows if x[1] + x[2] > 20); k += 1
        if not p.running(p.EXE): print("THE GAME IS GONE at %.0f s" % (time.time() - t0)); sys.exit(3)
        if m.box_up() or ab.unpause.paused(): boxes += 1; ab.clean()
        m.check(p.log_from(pos0))
    print("TOWN, HELD %.1f min with walks: game up, pictures with loud pixels %d, pad box / pause %d time(s), James at %s" % ((time.time() - t0) / 60, bad, boxes, [round(x) for x in ue.loc(ue.pawn())]))
except m.Hurt as e:
    print("STOP:", e)
finally:
    if p.running(p.EXE): g.poke(ab.RVA, ab.OLD)
