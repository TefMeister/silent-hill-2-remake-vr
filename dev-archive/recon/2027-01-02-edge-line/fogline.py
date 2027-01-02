"""fogline.py <label> [--from D] [--turn D] [--rows a,b] [--ref S] [--out DIR] [--set name=value ...] : THE LINE IN THE FOG after a quick turn. [ID SH2-082] 2027-01-02
Found in Tefa's clip of 2027-01-02 02:27 (frames 1502 to 1512): after a quick head turn, straight upright edges and box shapes stand in the FOG BAND
(the misty distance above the road), where the picture's old edge was. edgeline.py measures the ground and a reference 9 s later; the fog drifts in
9 s, so here every picture after the turn is compared with the one --ref seconds later (default 2), column by column (96 columns), in the rows of
the fog band (default 0.28,0.50 of the height). Printed per picture and eye: the biggest STEP between neighbouring column groups (of 255) and where;
a line = a step of several that stands at the same column and fades. James and the arms hidden; settings held and put back; the turn file removed."""
import os, sys, time, threading
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools", "sim")); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import edgeline as E, eyeshot
C, R = 96, 32
a = sys.argv[1:]
def opt(name, default):
    if name in a:
        i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
    return default
start, by, ref_s, out = float(opt("--from", 0)), float(opt("--turn", -25)), float(opt("--ref", 2.0)), opt("--out", None)
ra, rb = (float(x) for x in opt("--rows", "0.28,0.50").split(","))
sets = []
while "--set" in a:
    i = a.index("--set"); sets.append(a[i + 1].split("=", 1)); del a[i:i + 2]
label = a[0] if a else "run"
if os.path.exists(E.TURN): sys.exit("sh2vr_turn.txt is already there: stopped")
was = {}
for n, v in sets:
    d = E.get("console/cvar?name=" + n); was[n] = d.get("float")
    if was[n] is None: sys.exit("%s cannot be read: stopped" % n)
holding = [True]
def holder():
    while holding[0]:
        for n, v in sets: eyeshot.cvar(n, v)
        time.sleep(0.25)
if sets: threading.Thread(target=holder, daemon=True).start()
p, arm = E.pawn(), E.arms(); pics = []
if out: os.makedirs(out, exist_ok=True)
try:
    E.hide(p, arm, True); E.turn(start); time.sleep(8.0)
    E.take(); V = E.grids(C, R)
    E.turn(start + by); t0 = time.time()
    while time.time() - t0 < 4.0 + ref_s:
        if not E.take(): continue
        g = E.grids(C, R)
        if g: pics.append((time.time() - t0, g))
        if out and len(pics) in (3, 4, 5, 6, 8, 12):
            from PIL import Image
            Image.open(eyeshot.BMP).convert("RGB").save(os.path.join(out, "%s-t%05.2f.jpg" % (label, time.time() - t0)), quality=92)
finally:
    holding[0] = False; time.sleep(0.4)
    if os.path.exists(E.TURN): os.remove(E.TURN)
    E.hide(p, arm, False)
    for n in was: eyeshot.cvar(n, was[n])
r0, r1 = int(R * ra), int(R * rb)
def prof(g, e): return [sum(g[e][r][c] for r in range(r0, r1)) / (r1 - r0) for c in range(C)]
def dist(g, h): return sum(abs(x - y) for e in (0, 1) for x, y in zip(prof(g, e), prof(h, e))) / (2 * C)
last = pics[-1][1]; turned = [(t, g) for t, g in pics if dist(g, last) < dist(g, V)]
if len(turned) < 4: sys.exit("%s: no turned pictures" % label)
print("%s%s: the first turned picture %.2f s after the file was written; %d pictures" % (label, " " + str(sets) if sets else "", turned[0][0], len(turned)))
for k, (t, g) in enumerate(turned):
    later = next((h for u, h in turned if u >= t + ref_s), None)
    if later is None: break
    line = "  %5.2f s:" % (t - turned[0][0])
    for e, eye in ((0, "left"), (1, "right")):
        d = [x - y for x, y in zip(prof(g, e), prof(later, e))]
        # a step: the mean of 4 columns against the next 4
        steps = [(sum(d[c:c + 4]) - sum(d[c + 4:c + 8])) / 4 for c in range(2, C - 10)]
        m = max(range(len(steps)), key=lambda i: abs(steps[i])); spread = (sum(x * x for x in d) / C) ** 0.5
        line += "  %s eye: biggest step %+5.1f at column %2d of %d, the band's unrest %.1f" % (eye, steps[m], m + 6, C, spread)
    print(line)
    if k == 0:
        for e, eye in ((0, "left"), (1, "right")):
            d = [x - y for x, y in zip(prof(g, e), prof(later, e))]
            print("     %s eye, every second column, first turned picture minus %.0f s later: %s" % (eye, ref_s, " ".join("%+.0f" % ((d[c] + d[c + 1]) / 2) for c in range(0, C, 2))))
