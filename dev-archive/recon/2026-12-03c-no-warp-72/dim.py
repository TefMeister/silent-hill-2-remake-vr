"""dim.py <share>: the flashlight's two lights to <share> of their own brightness (1 = as the game made them). Says what it read back 2 s later."""
import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-03b-graded-bar"))
import ue
OWN = {"Light": 67.2, "VeryCloseSpotlight": 199.2}
share = float(sys.argv[1])
found = []
for r in ue.get("/api/explorer/search?query=SpotLightComponent&limit=80")["results"]:
    n = r.get("fullName") or ""
    if "PersistentLevel.Flashlight_BP_C" in n and n.split(".")[-1] in OWN: found.append((r["address"], n.split(".")[-1]))
for a, n in found: ue.call(a, "SetIntensity", {"NewIntensity": OWN[n] * share})
time.sleep(2)
for a, n in found: print("%s: %.1f (its own %.1f)" % (n, ue.field(a, "Intensity")["value"], OWN[n]))
