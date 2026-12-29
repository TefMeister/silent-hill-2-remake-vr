"""rays.py map x0 x1 y0 y1 step : the height of whatever lies under each point (a ray straight down from z 230), as a small map;
   rays.py ring x y z [reach] : how far the walls are from a point, every 15 degrees. [SH2-149] 2026-12-29"""
import json, math, sys, urllib.request, mq
def trace(a, b):
    r = urllib.request.Request(mq.B + "world/line_trace", data=json.dumps({"start": dict(zip("xyz", a)), "end": dict(zip("xyz", b))}).encode(), headers={"Content-Type": "application/json"})
    d = json.load(urllib.request.urlopen(r, timeout=8))
    if not d.get("hit"): return None
    return d["raw"]["outParams"]["OutHit"]
if sys.argv[1] == "map":
    x0, x1, y0, y1, st = map(float, sys.argv[2:7])
    xs = [x0 + i * st for i in range(int((x1 - x0) / st) + 1)]
    print("  y\\x " + " ".join("%6.0f" % x for x in xs))
    y = y1
    while y >= y0:
        row = []
        for x in xs:
            h = trace((x, y, 230), (x, y, -60)); row.append("%6.0f" % (230 - h["Distance"]) if h else "     .")
        print("%6.0f " % y + " ".join(row)); y -= st
else:
    x, y, z = map(float, sys.argv[2:5]); far = float(sys.argv[5]) if len(sys.argv) > 5 else 1500
    for a in range(0, 360, 15):
        h = trace((x, y, z), (x + far * math.cos(math.radians(a)), y + far * math.sin(math.radians(a)), z))
        print("%4d deg (dx %+.2f dy %+.2f): %s" % (a, math.cos(math.radians(a)), math.sin(math.radians(a)), "%.0f cm" % h["Distance"] if h else "nothing in %d" % far))
