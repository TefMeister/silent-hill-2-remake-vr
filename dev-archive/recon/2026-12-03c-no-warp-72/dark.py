import json, os, re, sys, time, urllib.request
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-03b-graded-bar"))
import ue
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
API = "http://localhost:8899/api/console/"
TORCH = "0x21DB79B4980"
def cmd(c):
    req = urllib.request.Request(API + "command", data=json.dumps({"command": c}).encode(), headers={"Content-Type": "application/json"})
    urllib.request.urlopen(req, timeout=5).read()
def ms(wait=8.0, take=21.0):
    time.sleep(wait); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", t)]
    return sum(v) / len(v) if v else float("nan")
f = lambda x: "%.1f ms = %.0f fps" % (x, 1000 / x)
FULL = ["r.Shadow.MaxResolution 1500", "r.ContactShadows 1", "r.VolumetricFog.GridPixelSize 8", "r.AmbientOcclusionLevels -1", "r.Lumen.Reflections.Allow 1", "r.ShadowQuality 5"]
SMALL = ["r.Shadow.MaxResolution 1024", "r.ContactShadows 0", "r.VolumetricFog.GridPixelSize 12", "r.AmbientOcclusionLevels 0", "r.Lumen.Reflections.Allow 0", "r.ShadowQuality 3"]
def torch_shadows(on): ue.call(TORCH, "SetCastShadows", {"bNewValue": on})
for c in FULL: cmd(c)
torch_shadows(True); cmd("r.Lumen.DiffuseIndirect.Allow 0")
cmd("r.ScreenPercentage 58"); print("MEDIUM, bounce light off, all else full:      ", f(ms()), flush=True)
cmd("r.ScreenPercentage 75"); print("ULTRA,  bounce light off, all else full:      ", f(ms()), flush=True)
torch_shadows(False);         print("ULTRA,  + flashlight shadows off:             ", f(ms()), flush=True)
for c in SMALL: cmd(c)
print("ULTRA,  + the six small ones:                 ", f(ms()), flush=True)
for c in FULL: cmd(c)
torch_shadows(True)
print("ULTRA,  bounce light off, all else full again:", f(ms()), flush=True)
cmd("r.ScreenPercentage 58")
print("left as: MEDIUM load, bounce light off, everything else full")
