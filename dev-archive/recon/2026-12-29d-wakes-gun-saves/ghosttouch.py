"""ghosttouch.py : is the empty figure on our spawner in the way? James is moved in small steps with collision ("Teleport" off: K2_SetActorLocation with bSweep) through its place; then does it react to him for 10 s? [SH2-149 step 7]"""
import time, mq, trial as t, killawake as k
sp, f = k.figure(); p = mq.loc(f); j = mq.james(); print("figure", {a: round(b) for a, b in p.items()}, "James", mq.loc(j))
cap = mq.field(f, "CapsuleComponent"); 
if isinstance(cap, dict):
    print("its capsule: half height", mq.call(cap["address"], "GetScaledCapsuleHalfHeight"), "radius", mq.call(cap["address"], "GetScaledCapsuleRadius"), "kind", mq.call(cap["address"], "GetCollisionObjectType"), "profile", mq.call(cap["address"], "GetCollisionProfileName"), "to a pawn", mq.call(cap["address"], "GetCollisionResponseToChannel", {"Channel": 2}))
t.james(p["x"] + 60, p["y"] - 200); time.sleep(1.0); a = mq.loc(f); hp = mq.field(mq.field(j, "MaiHealth")["address"], "_Health") if isinstance(mq.field(j, "MaiHealth"), dict) else None
time.sleep(10); print("after 10 s beside it: moved", round(mq.dist(a, mq.loc(f)), 1), "cm, doing", k.top(f), "James' health", hp, "->", mq.field(mq.field(j, "MaiHealth")["address"], "_Health") if hp is not None else None)
t.head(-90.0); t.james(-9965.0, 30240.0)
