"""force.py F [times=30] [gap=0.02]: AddPhysicForce(F) on the flower shop's right leaf N times, angle read before/after."""
import os, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
mv = [o["address"] for o in ue.get("/api/explorer/objects_by_class?className=/Script/SHProto.SHDoorMovementBaseComponent&limit=50")["results"] if o["fullName"].endswith("FlowerShop_SD_BP_C_1.RightDoorMovement")][0]
F = float(sys.argv[1]); n = int(sys.argv[2]) if len(sys.argv) > 2 else 30; gap = float(sys.argv[3]) if len(sys.argv) > 3 else 0.02
ang = lambda: ue.call(mv, "GetCurrentDoorAngle").get("result")
print("before", ang(), "has force", ue.call(mv, "HasPhysicForce").get("result"))
r = None
for i in range(n): r = ue.call(mv, "AddPhysicForce", {"MoveForce": F}); time.sleep(gap)
print("call said", r)
for t in (0.2, 0.5, 1.0, 2.0):
    time.sleep(t if t == 0.2 else t / 2); print("after ~%.1f s" % t, ang(), "moving", ue.call(mv, "WasPhysicMovingLastTick").get("result"))
