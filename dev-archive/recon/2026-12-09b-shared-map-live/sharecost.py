"""sharecost.py SEQ [take_s]: frame time (the plugin's alive: lines) with sh2vr_lightshare.txt set to each digit of SEQ
in turn (e.g. 01010), the head still; 5 s settle, then TAKE s read."""
import os, re, sys, time
P = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
LOG = os.path.join(P, "log.txt")
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import vb_sim

seq = sys.argv[1]; take = float(sys.argv[2]) if len(sys.argv) > 2 else 32.0
vb_sim.head(0.0, 1.7, 0.0, 0.0, -5.0)
for s in seq:
    with open(os.path.join(P, "sh2vr_lightshare.txt"), "w") as f: f.write(s + "\n")
    time.sleep(5); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg", t)]
    print("share %s: %s ms  (%s)" % (s, ("%.2f" % (sum(v) / len(v))) if v else "nan", ", ".join("%.1f" % x for x in v)), flush=True)
