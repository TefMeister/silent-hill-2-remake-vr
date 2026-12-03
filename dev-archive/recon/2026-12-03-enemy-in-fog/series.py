"""series.py <pairs> <modeA> <modeB> [tag]: clips taken turn about with the 10th number of sh2vr_warpscale.txt at modeA / modeB.
   A clip only counts when the game was not paused before and after it, the enemy exists, and it was 1.8 to 6 m from James
   at both ends. Prints one line a clip and the two means at the end."""
import os, subprocess, sys, time, math, numpy as np
import ue, unpause, enemy

N = int(sys.argv[1]); A, B = sys.argv[2], sys.argv[3]; tag = sys.argv[4] if len(sys.argv) > 4 else "s"
FILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "sh2vr_warpscale.txt")
START = (3189.0, 46843.0, 110.0)

def set_mode(m):
    open(FILE, "w").write("1.0 0 0 1 1.0 0.004 1 0 1 %s 1\n" % m); time.sleep(2.5)

def dist(e):
    a, b = ue.loc(e), ue.loc(ue.pawn())
    if a[0] is None: return None
    return math.hypot(a[0] - b[0], a[1] - b[1]) / 100.0

def ready():
    if unpause.paused():
        subprocess.run([sys.executable, "unpause.py"], stdout=subprocess.DEVNULL)
    e = open("enemy.txt").read().split()[0]
    if ue.loc(e)[0] is None:
        e, c = enemy.new(*START); open("enemy.txt", "w").write("%s %s\n" % (e, c)); time.sleep(1.0)
    return e

def clip(name):
    e = ready()
    out = subprocess.run([sys.executable, "rec.py", name, "1.2", str(START[0]), str(START[1])], capture_output=True, text=True).stdout
    d1 = None; p = unpause.paused()
    for ln in out.splitlines():
        if ln.startswith("enemy now at ("):
            try:
                x, y = [float(v) for v in ln.split("(")[1].split(")")[0].split(",")[:2]]; b = ue.loc(ue.pawn()); d1 = math.hypot(x - b[0], y - b[1]) / 100.0
            except ValueError: pass
    sc = subprocess.run([sys.executable, "score.py", name], capture_output=True, text=True).stdout.strip()
    ok = (not p) and d1 is not None and 1.8 <= d1 <= 6.0 and "runs |" in sc
    val = None
    if "enemy box: odd " in sc:
        val = (float(sc.split("enemy box: odd ")[1].split()[0]), float(sc.split("quiet strip: odd ")[1].split()[0]))
    print("%-10s %s end %.1f m%s | %s" % (name, "ok  " if ok else "VOID", d1 if d1 is not None else -1, " PAUSED" if p else "", sc[len(name) + 2:][:110]), flush=True)
    return val if ok else None

res = {A: [], B: []}
for k in range(N):
    for m in (A, B):
        set_mode(m)
        v = clip("%s_m%s_%d" % (tag, m, k))
        if v: res[m].append(v)
set_mode(0)
for m in (A, B):
    r = np.array(res[m]) if res[m] else np.zeros((0, 2))
    if len(r): print("mode %s: n=%d  enemy box odd mean %.3f (min %.3f max %.3f)  rest of strip %.3f" % (m, len(r), r[:, 0].mean(), r[:, 0].min(), r[:, 0].max(), r[:, 1].mean()))
    else: print("mode %s: no valid clip" % m)
