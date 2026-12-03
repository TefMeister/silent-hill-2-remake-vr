"""hold.py <share>: keeps the flashlight at <share> of its own brightness and its shadows off until the game closes (the game puts the brightness back by itself). Counts how often it had to."""
import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-03b-graded-bar"))
import ue
OWN = {"Light": 67.2, "VeryCloseSpotlight": 199.2}
share = float(sys.argv[1]); fixes = 0; misses = 0
while misses < 20:
    try:
        for r in ue.get("/api/explorer/search?query=SpotLightComponent&limit=80")["results"]:
            n = r.get("fullName") or ""; k = n.split(".")[-1]
            if "PersistentLevel.Flashlight_BP_C" not in n or k not in OWN: continue
            a = r["address"]; want = OWN[k] * share
            if abs(ue.field(a, "Intensity")["value"] - want) > 0.5:
                ue.call(a, "SetIntensity", {"NewIntensity": want}); fixes += 1
                print(time.strftime("%H:%M:%S"), k, "put back to", round(want, 1), "(%d times so far)" % fixes, flush=True)
            if k == "Light" and ue.field(a, "CastShadows")["value"]:
                ue.call(a, "SetCastShadows", {"bNewValue": False}); print(time.strftime("%H:%M:%S"), "shadows switched off again", flush=True)
        misses = 0
    except Exception:
        misses += 1
    time.sleep(1.0)
print("the game is gone; stopped")
