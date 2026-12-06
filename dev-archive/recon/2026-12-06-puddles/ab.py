"""ab.py <yaw> <pitch> <test> ...: each test name=value[,name=value]; picture + frame time with it, then put back.
   'base' = nothing changed. Pictures in pud/ab_<n>.png. Frame time from the plugin's alive: lines."""
import os, re, sys, time
H = os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon")
sys.path.insert(0, os.path.join(H, "2026-12-03b-graded-bar"))
sys.path.insert(0, os.path.join(H, "2026-12-03c-no-warp-72"))
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import sky, vb_sim
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pud")
def ms(take=10.0):
    pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg", t)]
    return sum(v) / len(v) if v else float("nan")
yaw, pitch = float(sys.argv[1]), float(sys.argv[2])
vb_sim.head(0.0, 1.7, 0.0, yaw, pitch); time.sleep(2)
for t in sys.argv[3:]:
    sets = [] if t == "base" else [x.split("=") for x in t.split(",")]
    old = {}
    for n, v in sets:
        old[n] = sky.cvar(n); sky.cmd("%s %s" % (n, v))
    time.sleep(5)
    tag = re.sub(r"[^A-Za-z0-9]+", "_", t)[-60:]
    p = os.path.join(OUT, "ab_" + tag + ".png"); vb_sim.screenshot(p)
    m = ms()
    for n, v in sets: sky.cmd("%s %g" % (n, old[n]))
    print("%-70s %.2f ms   was %s   %s" % (t, m, old, p), flush=True)
    time.sleep(2)
