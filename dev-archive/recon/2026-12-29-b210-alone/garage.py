"""garage.py <label> [stand s=20] [walk s=30] [burst]   James in the garage on the road to town, the window recorded. [ID SH2-179, F-753; F-762]
Puts James at (21022, 30818, -339), records the game's window (and the simulator's preview) with obs-rec.py, lets him stand,
then walk a little to and fro, and writes the times of each part (seconds into the clip) so flashscan.py can be run on them.
`burst`: no walk; stands 15 s, then 15 s with our own snapshots two a second, then 15 s without: can they be SEEN?
No snapshots otherwise (F-762). The start is startsim.sh road-sawmill-gate; this only drives a running game."""
import json, os, re, subprocess, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.join(H, "..")
for d in ("2026-12-03b-graded-bar", "../tools", "2026-12-17-loading-hitch"): sys.path.insert(0, os.path.join(R, d))
import ue, vbwalk   # VR Bench's stick: the connector's pad moves nobody while VR Bench is on (first garage run, 03:47)
OBS = os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/obs-rec.py")
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
EXE, SPOT = "SHProto-Win64-Shipping.exe", (21022.0, 30818.0, -330.0)
a = [x for x in sys.argv[1:] if x != "burst"]; label, burst = a[0], "burst" in sys.argv
stand, walk = float(a[1]) if len(a) > 1 else 20.0, float(a[2]) if len(a) > 2 else 30.0
NAMES = ("r.Lumen.TranslucencyReflections.FrontLayer.Allow", "r.Shadow.CSM.MaxCascades", "r.LumenScene.SurfaceCache.CardCaptureRefreshFraction",
         "r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget", "r.ScreenPercentage")


def obs(*w):
    r = subprocess.run([sys.executable, OBS, *w], capture_output=True, text=True); return (r.stdout + r.stderr).strip()


def cvar(n):
    try: return ue.get("/api/console/cvar?name=" + n).get("float")
    except Exception as e: return str(e)[:40]


pawn = ue.pawn(); ue.setloc(pawn, *SPOT); time.sleep(6.0)
print(time.strftime("%H:%M:%S"), label, "James at", [round(v) for v in ue.loc(pawn)], {n.split(".")[-1]: cvar(n) for n in NAMES}, flush=True)
print(obs("start", EXE, label, "--game", "silent-hill-2-remake-vr").splitlines()[-1:], flush=True)
t0 = time.time(); parts = {}
def part(name, secs, f=None):
    s = time.time() - t0
    if f is None: time.sleep(secs)
    else: f(secs)
    parts[name] = (round(s, 1), round(time.time() - t0, 1))
def to_and_fro(secs):   # forward, back, left, right, a step and a half each; ends where it began, give or take a wall
    e, k = time.time() + secs, 0
    while time.time() < e:
        x, y = ((0, 1), (0, -1), (-1, 0), (1, 0))[k % 4]; vbwalk.stick(x, y, 1.3); time.sleep(0.4); k += 1
        where.append([round(v) for v in ue.loc(pawn)])
def shots(secs):
    import eyeshot; e, k = time.time() + secs, 0
    while time.time() < e: k += bool(eyeshot.take(1.0)); time.sleep(0.1)
    print("   snapshots taken:", k, flush=True)
where = []
if burst: part("before", 15); part("snapshots", 15, shots); part("after", 15)
else: part("stand", stand); part("walk", walk, to_and_fro)
said = obs("stop"); print(said, flush=True)
clips = [c for c in re.findall(r"([A-Za-z]:[^\n]*?\.mp4)", said)]
print(json.dumps({"label": label, "parts": parts, "clips": clips, "places walked": where[:8]}), flush=True)
print("end", [round(v) for v in ue.loc(pawn)], {n.split(".")[-1]: cvar(n) for n in NAMES[:4]})
