"""ghost.py : the figure on our spawner after a load: alive? a mind? a body? can it hurt? [SH2-149 step 7]"""
import mq, killawake as k
sp, f = k.figure(); print("spawner", sp, {n: mq.field(sp, n) for n in ("_Spawned", "_Enabled", "_AutoSpawn", "AutoRespawn", "Dead On Spawn", "Spawn Death Type", "MonsterLethargic")})
print("figure class pointer", (mq.field(sp, "_ActorToSpawn") or {}).get("fullName"))
if f:
    h = mq.field(f, "MaiHealth"); me = mq.field(f, "Mesh"); c = mq.call(f, "GetController"); cap = mq.field(f, "CapsuleComponent")
    print("figure", f, mq.loc(f), "health", mq.field(h["address"], "_Health") if isinstance(h, dict) else h, "dead", mq.call(f, "IsDead"), "hidden", mq.field(f, "bHidden"))
    print("model", mq.field(me["address"], "SkeletalMesh") if isinstance(me, dict) else me, "| skinned", mq.field(me["address"], "SkinnedAsset") if isinstance(me, dict) else None)
    print("controller", c.get("className") if isinstance(c, dict) else c, "mind", mq.call(c["address"], "IsBehaviorTreeRunning") if isinstance(c, dict) else None, "| capsule collision", mq.call(cap["address"], "GetCollisionEnabled") if isinstance(cap, dict) else None)
for c, n, a in mq.find("_CH_C", 80):
    p = mq.loc(a) if "Default__" not in n else None
    if isinstance(p, dict) and mq.dist(p, {"x": -10000, "y": 30600, "z": 100}) < 900: print("   near:", c, {x: round(v) for x, v in p.items()}, "dead", mq.call(a, "IsDead"))
