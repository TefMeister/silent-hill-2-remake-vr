"""rowsread.py <file.json> : every engine setting our tuning rows touch, read from the running game; what differs from the last call with the
same file is printed. So two halves of a test differ in what is meant and nothing else. [ID SH2-179]"""
import json, os, re, sys
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(H, "..", "2026-12-03b-graded-bar")); import ue
names = sorted(set(re.findall(r'L"(r\.[A-Za-z0-9_.]+)"', open(os.path.join(H, "..", "..", "native", "src", "tuning.cpp"), encoding="utf-8").read())))
now = {}
for n in names:
    try: now[n] = ue.get("/api/console/cvar?name=" + n).get("float")
    except Exception: now[n] = None
old = json.load(open(sys.argv[1])) if os.path.exists(sys.argv[1]) else None
json.dump(now, open(sys.argv[1], "w"))
print("  %d settings read%s" % (len(now), "" if old is None else "; changed since the last look: " + (", ".join("%s %s -> %s" % (k, old.get(k), v) for k, v in now.items() if old.get(k) != v) or "nothing")), flush=True)
