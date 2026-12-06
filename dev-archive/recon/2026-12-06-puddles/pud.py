"""pud.py look <tag> [yaw] [pitch] | set name=value ... | get name ...  : puddle-reflection pictures on the pretend headset"""
import os, sys, time
H = os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon")
sys.path.insert(0, os.path.join(H, "2026-12-03b-graded-bar"))
sys.path.insert(0, os.path.join(H, "2026-12-03c-no-warp-72"))
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import ue, sky, vb_sim
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pud")
os.makedirs(OUT, exist_ok=True)
a = sys.argv[1:]
if a[0] == "look":
    yaw = float(a[2]) if len(a) > 2 else 0.0
    pitch = float(a[3]) if len(a) > 3 else -25.0
    vb_sim.head(0.0, 1.7, 0.0, yaw, pitch); time.sleep(float(os.environ.get("SETTLE", "3")))
    p = os.path.join(OUT, a[1] + ".png"); vb_sim.screenshot(p); print(p)
elif a[0] == "set":
    for t in a[1:]:
        n, v = t.split("="); print(n, "was", sky.cvar(n)); sky.cmd("%s %s" % (n, v)); print(n, "now", sky.cvar(n))
elif a[0] == "get":
    for n in a[1:]:
        try: print(n, sky.cvar(n))
        except Exception: print(n, "NOT FOUND")
elif a[0] == "loc":
    P = ue.pawn(); print(ue.loc(P), ue.call(P, "K2_GetActorRotation").get("result"))
elif a[0] == "move":  # move <forward m> <right m>: relative to the pawn's facing
    import math
    P = ue.pawn(); x, y, z = ue.loc(P); r = ue.call(P, "K2_GetActorRotation").get("result") or {}
    yw = math.radians(r.get("y", 0.0))
    f, rt = float(a[1]) * 100, float(a[2]) * 100
    nx = x + f * math.cos(yw) - rt * math.sin(yw); ny = y + f * math.sin(yw) + rt * math.cos(yw)
    print(ue.setloc(P, nx, ny, z + 20)); print(ue.loc(P))
elif a[0] == "goto":
    P = ue.pawn(); print(ue.setloc(P, float(a[1]), float(a[2]), float(a[3])))
