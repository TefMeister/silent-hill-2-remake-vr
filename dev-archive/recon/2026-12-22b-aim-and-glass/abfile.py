"""abfile.py FILE "TEXT_A" "TEXT_B" [rounds]: A/B/A/B frame times with a profile switch file. TEXT "-" = the file away.
Each reading is measure.ms() (the mod's own heartbeat with a pawn; a paused game, a box or a load throws it away)."""
import os, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-09f-first-person", "2026-12-10d-less-to-draw"): sys.path.insert(0, os.path.join(R, d))
import measure as m
P = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", sys.argv[1])
def put(t):
    if t == "-":
        if os.path.exists(P): os.remove(P)
    else:
        with open(P, "w") as f: f.write(t.replace("\\n", "\n") + "\n")
    time.sleep(7)
keep = open(P).read() if os.path.exists(P) else None
a, b = [], []
try:
    for i in range(int(sys.argv[4]) if len(sys.argv) > 4 else 3):
        put(sys.argv[2]); a.append(m.ms()); put(sys.argv[3]); b.append(m.ms())
        print("round %d: A %.2f ms, B %.2f ms" % (i + 1, a[-1], b[-1]), flush=True)
finally:
    if keep is None:
        if os.path.exists(P): os.remove(P)
    else: open(P, "w").write(keep)
print("A mean %.2f, B mean %.2f, B - A %+.2f ms" % (sum(a) / len(a), sum(b) / len(b), sum(b) / len(b) - sum(a) / len(a)))
