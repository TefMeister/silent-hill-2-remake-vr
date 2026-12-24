"""abtime2.py ROUNDS SECS PHASES (e.g. ABDE): abtime.py of 2026-12-20f plus phase E = the engine switches of D WITHOUT the worker way
(the control: which half does the work), and the phases to run given by letter. The old text:
abtime.py ROUNDS [SECS]: SH2-049 on the real headset, James standing still outdoors. Each phase sets the worker way
(sh2vr_rdgworkers.txt) and engine switches through the connector, waits 8 s, then averages the mod's `alive:` frame
times over SECS (default 20). Phases per round: A = the game's own; B = the worker way; C = the worker way + bigger
pass groups (PassMin 16, PassMax 128); D = C + fewer, fuller command lists (r.RHICmdMinDrawsPerParallelCmdList 256);
then back to A. Every switch is put back at the end. Prints one line per phase and a summary."""
import os, sys, time, re, json, urllib.request
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
PROF = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
LOG = os.path.join(PROF, "log.txt"); SW = os.path.join(PROF, "sh2vr_rdgworkers.txt")
B = "http://127.0.0.1:8899"
def cvar(name, val=None):
    if val is None: return ue.get("/api/console/cvar?name=" + name).get("float")
    return ue.post("/api/console/cvar", {"name": name, "value": str(val)})
DEFAULTS = {"r.RDG.ParallelExecute.PassMin": 1, "r.RDG.ParallelExecute.PassMax": 32, "r.RHICmdMinDrawsPerParallelCmdList": 64}
PHASES = {
    "E": (0, {"r.RDG.ParallelExecute.PassMin": 16, "r.RDG.ParallelExecute.PassMax": 128, "r.RHICmdMinDrawsPerParallelCmdList": 256}),
    "A": (0, {}),
    "B": (1, {}),
    "C": (1, {"r.RDG.ParallelExecute.PassMin": 16, "r.RDG.ParallelExecute.PassMax": 128}),
    "D": (1, {"r.RDG.ParallelExecute.PassMin": 16, "r.RDG.ParallelExecute.PassMax": 128, "r.RHICmdMinDrawsPerParallelCmdList": 256}),
}
def setphase(p, say=False):
    w, cv = PHASES[p]
    if w: open(SW, "w").write("1")
    elif os.path.exists(SW): os.remove(SW)
    for k, d in DEFAULTS.items():
        cvar(k, cv.get(k, d))
        if say: print("   ", k, "now", cvar(k))
def alive_ms(secs):
    pos = os.path.getsize(LOG); time.sleep(secs)
    with open(LOG, "rb") as f: f.seek(pos); t = f.read().decode(errors="ignore")
    ms = [float(m) for m in re.findall(r"alive: frame \d+, ([\d.]+) ms avg", t)]
    pz = [l for l in t.splitlines() if "alive:" in l and "paused no" not in l]
    return ms, len(pz)
rounds = int(sys.argv[1]); secs = float(sys.argv[2]) if len(sys.argv) > 2 else 20
res = {p: [] for p in PHASES}
order = []
for r in range(rounds): order += list(sys.argv[3])
order += ["A"]
try:
    for p in order:
        setphase(p, say=(p in ("C", "D") and not res[p])); time.sleep(8)
        ms, npz = alive_ms(secs)
        avg = sum(ms) / len(ms) if ms else float("nan")
        res[p].append(avg)
        print("%s  phase %s: %.2f ms (%s)%s" % (time.strftime("%H:%M:%S"), p, avg, ", ".join("%.1f" % m for m in ms),
              "  NOT ALL 'paused no'" if npz else ""), flush=True)
finally:
    setphase("A")
for p, v in res.items(): print("SUMMARY %s: %s  mean %.2f ms" % (p, ", ".join("%.2f" % x for x in v), sum(v) / len(v) if v else float("nan"))) if v else None
