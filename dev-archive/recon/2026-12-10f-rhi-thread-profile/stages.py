"""stages.py <test> ...: the draws per STAGE (b083's "cmdcount: stages" line) with each setting, against the base.
A stage is named by its targets: 0+d = depth only, 1+d, 3+d, 6+d ... Both eyes and all sizes of the eye picture are
added together; everything else is "other". Console settings are put back after each test."""
import os, re, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-10d-less-to-draw"))
import measure as m
sky = m.sky

def read(wait=4.0, take=3.2):
    time.sleep(wait); pos = os.path.getsize(m.LOG); time.sleep(take)
    text = m.read_from(pos); m.check(text)
    lines = re.findall(r"cmdcount: stages \(.*?\): (.*)", text)
    if not lines: raise m.Hurt("no stages line")
    tot = {}
    for line in lines:
        for w, h, x, t, d, i in re.findall(r"(\d+)x(\d+)@(\d+),(\d+\+?d?): (\d+)/(\d+)", line):
            big = int(w) >= 700 and int(h) >= 700 and int(w) < 1000
            k = t if big else "other"
            a = tot.setdefault(k, [0, 0]); a[0] += int(d) / len(lines); a[1] += int(i) / len(lines)
    return tot

def fmt(t): return "  ".join("%s %4.0f/%-3.0f" % (k, t[k][0], t[k][1]) for k in sorted(t, key=lambda k: -t[k][0]))

base = read(0.5)
print("%-44s %s" % ("BASE (draws/indirect, both eyes)", fmt(base)), flush=True)
try:
    for test in sys.argv[1:]:
        sets = [x.split("=") for x in test.split(",")]
        old = {}
        for n, _ in sets:
            try: old[n] = sky.cvar(n)
            except Exception: old[n] = None
        if any(v is None for v in old.values()): print("%-44s not in this game" % test[:44]); continue
        for n, v in sets: sky.cmd("%s %s" % (n, v))
        try: got = read()
        finally:
            for n in old: sky.cmd("%s %g" % (n, old[n]))
        diff = "  ".join("%s %+.0f" % (k, got.get(k, [0, 0])[0] - base.get(k, [0, 0])[0]) for k in sorted(set(base) | set(got)) if abs(got.get(k, [0, 0])[0] - base.get(k, [0, 0])[0]) >= 15)
        print("%-44s %s" % (test[:44], diff or "no change"), flush=True)
        time.sleep(1.5)
except m.Hurt as e:
    print("STOP:", e); sys.exit(2)
