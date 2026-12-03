import json, os, re, sys, time, urllib.request, urllib.parse
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
API = "http://localhost:8899/api/console/"
def get(name):
    with urllib.request.urlopen(API + "cvar?name=" + urllib.parse.quote(name), timeout=5) as r:
        return json.load(r)["float"]
def cmd(c):
    req = urllib.request.Request(API + "command", data=json.dumps({"command": c}).encode(), headers={"Content-Type": "application/json"})
    urllib.request.urlopen(req, timeout=5).read()
def ms(wait=8.0, take=16.0):
    time.sleep(wait); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", t)]
    return sum(v) / len(v) if v else float("nan")
def fmt(x): return "%.1f ms = %.0f fps" % (x, 1000 / x)
mode = sys.argv[1]
tests = [t.split("=") for t in sys.argv[2:]]
if mode == "each":
    base = ms(2); print("BASE", fmt(base), flush=True)
    for name, val in tests:
        try: old = get(name)
        except Exception: print(name, "NOT FOUND"); continue
        cmd("%s %s" % (name, val)); m = ms(); cmd("%s %g" % (name, old))
        print("%s %g -> %s: %s (%+.1f)" % (name, old, val, fmt(m), m - base), flush=True)
    print("BASE again", fmt(ms()))
else:   # stack: applied one after another and LEFT ON
    print("BASE", fmt(ms(2)), flush=True)
    for name, val in tests:
        old = get(name); cmd("%s %s" % (name, val))
        print("+ %s %g -> %s: %s" % (name, old, val, fmt(ms())), flush=True)
