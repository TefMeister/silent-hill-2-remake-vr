"""fps.py <seconds> [yaw ...]: frame time from the plugin's alive: lines with the head still at each yaw."""
import os, re, sys, time
H = os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon")
sys.path.insert(0, os.path.join(H, "2026-12-03b-graded-bar"))
sys.path.insert(0, os.path.join(H, "2026-12-03c-no-warp-72"))
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import sky, vb_sim
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pud")
secs = float(sys.argv[1]); yaws = [float(y) for y in sys.argv[2:]] or [0.0]
print("bounce r.Lumen.DiffuseIndirect.Allow =", sky.cvar("r.Lumen.DiffuseIndirect.Allow"), " ScreenPercentage =", sky.cvar("r.ScreenPercentage"))
allv = []
for y in yaws:
    vb_sim.head(0.0, 1.7, 0.0, y, 0.0); time.sleep(4)
    pos = os.path.getsize(LOG); time.sleep(secs)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg", t)]
    allv += v
    m = sum(v) / len(v) if v else float("nan")
    print("yaw %4.0f: %s ms  -> %.1f ms avg, %.0f fps" % (y, " ".join("%.1f" % x for x in v), m, 1000 / m), flush=True)
    vb_sim.screenshot(os.path.join(OUT, "armory_%d.png" % int(y)))
m = sum(allv) / len(allv)
print("ALL: %.2f ms, %.1f fps (%d readings)" % (m, 1000 / m, len(allv)))
