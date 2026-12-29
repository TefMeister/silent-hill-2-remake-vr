"""aimmap.py : James at the desk; the pretend head pointed (by the ray's own start) at a grid of spots on the desk top; which thing is looked at (state 2) from each. [SH2-151]"""
import math, struct, sys, time, mq, row, trial as t
j = mq.james(); d = int(mq.field(j, "RaycastDetector")["address"], 16)
def ray(): return struct.unpack("<6d", row.mem(d + 0x318, 48))
def aim(x, y, z):
    for k in range(2):
        v = ray(); t.head(math.degrees(math.atan2(y - v[1], x - v[0])), math.degrees(math.atan2(z - v[2], math.hypot(x - v[0], y - v[1])))); time.sleep(0.45)
def near():
    out = {}
    for i in mq.of("/Script/SHProto.SHItemBase"):
        p = mq.loc(i["address"])
        if isinstance(p, dict) and mq.dist(p, mq.loc(j)) < 300: out[(mq.field(i["address"], "ItemData") or {}).get("RowName")] = (i["address"], p, mq.field(i["address"], "InteractionIcon")["address"])
    return out
if __name__ == "__main__":
    jx, jy = (float(sys.argv[1]), float(sys.argv[2])) if len(sys.argv) > 2 else (-10000.0, 30690.0)
    t.james(jx, jy); time.sleep(0.6); n = near(); print({k: {a: round(b) for a, b in v[1].items()} for k, v in n.items()})
    for part in ("InteractionDetectableShape", "InteractionProximitySphere"):
        for k, v in n.items():
            c = mq.field(v[0], part)["address"]; print(part, k, "extent", mq.field(c, "BoxExtent") if "Shape" in part else mq.field(c, "SphereRadius"), "at", mq.call(c, "K2_GetComponentLocation"), "turned", mq.call(c, "K2_GetComponentRotation"), "scale", mq.call(c, "K2_GetComponentScale"))
    for x, y in ((-10045, 30692), (-10045, 30680), (-10045, 30665), (-10045, 30705), (-10040, 30717), (-10060, 30692)):
        aim(x, y, 92.0); v = ray(); s = (92 - v[2]) / v[5]
        print("aimed %d %d, ray meets the desk at %.0f %.0f:" % (x, y, v[0] + s * v[3], v[1] + s * v[4]), {k: (mq.field(q[2], "State") or {}).get("value") for k, q in n.items()}, flush=True)
