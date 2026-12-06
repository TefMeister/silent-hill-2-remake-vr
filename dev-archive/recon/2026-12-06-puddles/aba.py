"""aba.py <place> <yaw> <test> ...: A/B/A frame time (plugin alive: lines) and pictures of B and A for each test."""
import os, re, sys, time
H = os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon")
sys.path.insert(0, os.path.join(H, "2026-12-03b-graded-bar"))
sys.path.insert(0, os.path.join(H, "2026-12-03c-no-warp-72"))
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import sky, vb_sim
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "bq")
os.makedirs(OUT, exist_ok=True)
def ms(take=16.0):
    time.sleep(5); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg", t)]
    return sum(v) / len(v) if v else float("nan")
place, yaw = sys.argv[1], float(sys.argv[2])
vb_sim.head(0.0, 1.7, 0.0, yaw, -5.0); time.sleep(2)
print("bounce =", sky.cvar("r.Lumen.DiffuseIndirect.Allow"), flush=True)
a = ms(); vb_sim.screenshot(os.path.join(OUT, "%s_%d_A.png" % (place, yaw)))
for i, t in enumerate(sys.argv[3:]):
    sets = [x.split("=") for x in t.split(",")]
    old = {n: sky.cvar(n) for n, _ in sets}
    for n, v in sets: sky.cmd("%s %s" % (n, v))
    b = ms(); vb_sim.screenshot(os.path.join(OUT, "%s_%d_B%d.png" % (place, yaw, i)))
    for n, _ in sets: sky.cmd("%s %g" % (n, old[n]))
    a2 = ms()
    print("%s yaw %4.0f  %-75s A %.2f  B %.2f  A2 %.2f  saves %.2f ms  (was %s)" % (place, yaw, t, a, b, a2, (a + a2) / 2 - b, old), flush=True)
    a = a2
