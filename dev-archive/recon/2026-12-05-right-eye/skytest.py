"""skytest.py <setter> <value> [<setter> <value> ...]: call a setter on the weather controller's sky light (for example
   SetIndirectLightingIntensity 1), read both eyes at the spot2 place every 2 s for 8 s, say whether the game put the
   value back, then call the setter again with the value read before. The controller may write its own value back at
   once (KNOWN.md, 2026-12-03): the read-back says so."""
import json, sys, time
import spot2
from spot2 import ue

FIELD = {"SetIndirectLightingIntensity": ("IndirectLightingIntensity", "NewIntensity"),
         "SetVolumetricScatteringIntensity": ("VolumetricScatteringIntensity", "NewIntensity"),
         "SetIntensity": ("Intensity", "NewIntensity")}


def sky_light():
    d = ue.get("/api/explorer/search?query=AtmospheresCtrl_C_1.SkyLight&limit=10")
    return [r for r in d["results"] if r["className"] == "SkyLightComponent"][0]["address"]


def row(tag):
    r = spot2.look("sky-" + tag)
    print("  %-10s " % tag + "   ".join("%s L %5.1f R %5.1f (%.2f)" % (n, l, rr, rr / max(l, 0.1)) for n, l, rr in r), flush=True)


S = sky_light()
pairs = list(zip(sys.argv[1::2], sys.argv[2::2]))
old = {}
row("before")
for setter, v in pairs:
    f, arg = FIELD[setter]
    old[setter] = ue.field(S, f).get("value")
    print("  %s(%s): %s" % (setter, v, json.dumps(ue.call(S, setter, {arg: float(v)}))[:120]))
for s in (2, 4, 6, 8):
    time.sleep(2.0); row("%d s" % s)
for setter, v in pairs:
    f, arg = FIELD[setter]
    print("  %s reads %s now (was %s)" % (f, ue.field(S, f).get("value"), old[setter]))
    ue.call(S, setter, {arg: float(old[setter])})
time.sleep(4.0); row("put back")
