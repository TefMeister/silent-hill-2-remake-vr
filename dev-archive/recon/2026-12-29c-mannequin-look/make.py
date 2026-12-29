"""make.py : helpers that MAKE things in the running game through the connector (throwaway look, SH2-149 step 1).
   actor(class address, x, y, z, yaw) -> the new actor's address (the engine's deferred spawn, finished at once)."""
import json, math, mq
GS = "0x0"
def gs():
    global GS
    if GS == "0x0": GS = [a for c, f, a in mq.find("Default__GameplayStatics", 5)][0]
    return GS
def xform(x, y, z, yaw=0.0):
    h = math.radians(yaw) / 2
    return {"Rotation": {"X": 0.0, "Y": 0.0, "Z": math.sin(h), "W": math.cos(h)}, "Translation": {"X": x, "Y": y, "Z": z}, "Scale3D": {"X": 1.0, "Y": 1.0, "Z": 1.0}}
def actor(cls, x, y, z, yaw=0.0, handling=1):
    t = xform(x, y, z, yaw)
    a = mq.call(gs(), "BeginDeferredActorSpawnFromClass", {"WorldContextObject": mq.james(), "ActorClass": cls, "SpawnTransform": t, "CollisionHandlingOverride": handling, "Owner": None, "TransformScaleMethod": 1})
    if not isinstance(a, dict) or not a.get("address"): return "begin failed: %s" % json.dumps(a)[:300]
    f = mq.call(gs(), "FinishSpawningActor", {"Actor": a["address"], "SpawnTransform": t, "TransformScaleMethod": 1})
    return (f or a).get("address") if isinstance(f or a, dict) else a["address"]
