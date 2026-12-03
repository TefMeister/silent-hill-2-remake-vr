import os, re, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-03b-graded-bar"))
import ue
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
def ms(wait=8.0, take=21.0):
    time.sleep(wait); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", t)]
    return sum(v) / len(v) if v else float("nan")
def lights():
    out = []
    d = ue.get("/api/explorer/search?query=SpotLightComponent&limit=80")
    for r in d["results"]:
        n = r.get("fullName") or r.get("name") or ""
        if "PersistentLevel.Flashlight_BP_C" in n: out.append((r["address"], n.split(".")[-1]))
    return out
L = lights()
def show():
    for a, n in L:
        print("  %s: visible %s, intensity %s, casts shadows %s, indirect %s" % (n, ue.call(a, "IsVisible").get("result"),
              ue.field(a, "Intensity"), ue.field(a, "CastShadows"), ue.field(a, "IndirectLightingIntensity")), flush=True)
def shadows(on):
    for a, n in L: ue.call(a, "SetCastShadows", {"bNewValue": on})
def indirect(v):
    for a, n in L: ue.call(a, "SetIndirectLightingIntensity", {"NewIntensity": v})
if sys.argv[1] == "show": show(); sys.exit()
if sys.argv[1] == "set":
    shadows(sys.argv[2] == "1"); indirect(float(sys.argv[3])); show(); sys.exit()
show()
f = lambda x: "%.1f ms = %.0f fps" % (x, 1000 / x)
print("A  as it is:              ", f(ms(2)), flush=True)
shadows(False); print("B  torch shadows off:     ", f(ms()), flush=True)
indirect(0.0);  print("C  + torch bounce off:    ", f(ms()), flush=True)
shadows(True);  print("D  bounce off only:       ", f(ms()), flush=True)
indirect(1.0);  print("A2 as it was:             ", f(ms()), flush=True)
shadows(False); indirect(0.0); print("C2 both off again:        ", f(ms()), flush=True)
shadows(True); indirect(1.0);  print("A3 as it was:             ", f(ms()), flush=True)
show()
