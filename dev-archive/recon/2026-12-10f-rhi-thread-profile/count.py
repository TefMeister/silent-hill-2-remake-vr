"""count.py <test> ...: how many graphics commands a frame each setting costs (b081's cmdcount line, exact, no timing).
A test is name=value[,name=value] (console settings, put back after). Prints the base line, then each test's numbers
and the change in draws. Needs sh2vr_cmdcount.txt in the profile. Stops when James is hurt (measure.py's check)."""
import os, re, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-10d-less-to-draw"))
import measure as m
sky = m.sky
KEYS = ["submits", "lists opened", "barriers", "draws", "compute jobs", "indirect draws", "pipeline changes"]

def read(wait=4.0, take=3.0):
    time.sleep(wait); pos = os.path.getsize(m.LOG); time.sleep(take)
    text = m.read_from(pos); m.check(text)
    rows = []
    for line in re.findall(r"cmdcount: per frame.*", text):
        rows.append([float(re.search(re.escape(k) + r" ([\d.]+)", line).group(1)) for k in KEYS])
    if not rows: raise m.Hurt("no cmdcount line")
    frames = re.findall(r"alive: frame \d+, ([\d.]+) ms avg", text)
    return [sum(c) / len(c) for c in zip(*rows)], (float(frames[-1]) if frames else 0.0)

def fmt(v): return "  ".join("%s %6.0f" % (k.split()[0][:8], x) for k, x in zip(KEYS, v))

base, ms0 = read(0.5)
print("%-58s %s  | %.1f ms" % ("BASE", fmt(base), ms0), flush=True)
try:
    for test in sys.argv[1:]:
        sets = [x.split("=") for x in test.split(",")]
        old = {}
        for n, _ in sets:
            try: old[n] = sky.cvar(n)
            except Exception: old[n] = None
        if any(v is None for v in old.values()):
            print("%-58s not in this game: %s" % (test[:58], [n for n in old if old[n] is None])); continue
        for n, v in sets: sky.cmd("%s %s" % (n, v))
        try: got, ms = read()
        finally:
            for n in old: sky.cmd("%s %g" % (n, old[n]))
        print("%-58s %s  | %.1f ms | draws %+.0f, indirect %+.0f, compute %+.0f, barriers %+.0f" % (test[:58], fmt(got), ms, got[3] - base[3], got[5] - base[5], got[4] - base[4], got[2] - base[2]), flush=True)
        time.sleep(2.0)
except m.Hurt as e:
    print("STOP:", e); sys.exit(2)
