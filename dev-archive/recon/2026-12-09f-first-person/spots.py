"""spots.py: every loaded traversal spot: distance from James, kind, enabled / unavailable, its forward."""
import sys, os, math, json
sys.path.insert(0, os.path.join("..", "2026-12-03b-graded-bar"))
import ue
me = ue.loc(ue.pawn())
rows = []
for o in ue.get("/api/explorer/objects_by_class?className=/Script/SHProto.SHTraversalBase&limit=200")["results"]:
    n = o["fullName"]
    if "Default__" in n: continue
    a = o["address"]; l = ue.loc(a)
    if l[0] is None or (l[0] == 0 and l[1] == 0): continue
    comp = None
    for k in ("TraversalObstacleComponent", "TraversalComponent", "TraversalObstacleExtendedComponent", "TraversalClimbComponent"):
        try:
            f = ue.field(a, k); v = f.get("value", f)
            if isinstance(v, dict) and v.get("address"): comp = v["address"]; break
        except Exception: pass
    en = un = ty = None
    if comp:
        en = ue.call(comp, "IsEnabled").get("result"); un = ue.call(comp, "IsUnavailable").get("result")
        try: ty = ue.field(comp, "Type").get("value")
        except Exception: pass
    fw = ue.call(a, "GetActorForwardVector").get("result") or {}
    rows.append((math.dist(me, l), a, n.split(".")[-1], [round(v) for v in l], comp, en, un, ty, round(math.degrees(math.atan2(fw.get("y", 0), fw.get("x", 1))))))
for r in sorted(rows): print("%6.0f cm %s %-34s %s comp %s enabled %s unavailable %s type %s fwd yaw %s" % r)
