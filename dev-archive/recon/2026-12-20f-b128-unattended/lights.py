"""lights.py [RADIUS_CM=1500]: SH2-084. Every light near James that is on and casts shadows: its class, distance,
lighting channels (0 1 2), mobility, intensity. The shadow body is on channels 0 1 0 ("010") since b040: a light
without channel 1 shadows the IK arms (channel 0) and not the body."""
import os, sys, json, math
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
R = float(sys.argv[1]) if len(sys.argv) > 1 else 1500
me = ue.loc(ue.pawn())
print("James at", [round(v) for v in me])
rows = []
for cls in ("PointLightComponent", "SpotLightComponent", "RectLightComponent", "DirectionalLightComponent"):
    for o in ue.get("/api/explorer/objects_by_class?className=/Script/Engine.%s&limit=5000" % cls)["results"]:
        if "Default__" in o["fullName"]: continue
        a = o["address"]
        try:
            p = ue.call(a, "K2_GetComponentLocation").get("result") or {}
            d = math.dist(me, (p.get("x", 0), p.get("y", 0), p.get("z", 0))) if cls != "DirectionalLightComponent" else 0
            if d > R: continue
            vis = ue.call(a, "IsVisible").get("result")
            v = lambda n: (ue.field(a, n) or {}).get("value")
            cs = v("CastShadows"); chv = v("LightingChannels") or {}; mob = v("Mobility"); inten = v("Intensity")
            ch = "".join("1" if chv.get("bChannel%d" % i) else "0" for i in range(3))
        except Exception as e:
            continue
        rows.append((d, cls.replace("Component", ""), o["fullName"].split(".")[-2][-40:] + "." + o["fullName"].split(".")[-1][-30:], vis, cs, ch, mob, inten))
for r in sorted(rows, key=lambda r: r[0]):
    d, c, n, vis, cs, ch, mob, inten = r
    print("%6.0f cm  %-16s %-72s on %-5s shadows %-5s ch %s mob %s int %s" % (d, c, n, vis, cs, ch, json.dumps(mob)[:24], inten))
