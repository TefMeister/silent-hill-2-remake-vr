"""heavy.py <console line> ...: put console lines, wait, say the frame time and the draws a frame (is the scene off the 90 Hz cap?)."""
import os, sys, time, re
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-10d-less-to-draw"): sys.path.insert(0, os.path.join(R, d))
import pressrun as p, measure as m
for c in sys.argv[1:]: m.sky.cmd(c)
print("%.2f ms" % m.ms(), flush=True)
l = [x for x in p.log_from(max(0, p.log_len() - 6000)).splitlines() if "cmdcount: per frame" in x]
print(re.search(r"draws [\d.]+ \([\d.]+\)", l[-1]).group(0) if l else "no count")
