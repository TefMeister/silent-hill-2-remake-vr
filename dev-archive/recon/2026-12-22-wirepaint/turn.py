"""turn.py YAW [PITCH]: turn James (and the controller's view) to a world yaw, through the connector. For pointing the
real headset lying on the desk at the road: the headset cannot be turned by a script, James can."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen"))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09f-first-person"))
import pressrun as p
ue = p.ue
pawn = ue.pawn()
rot = {"Pitch": float(sys.argv[2]) if len(sys.argv) > 2 else 0.0, "Yaw": float(sys.argv[1]), "Roll": 0.0}
print(ue.call(pawn, "K2_SetActorRotation", {"NewRotation": rot, "bTeleportPhysics": True}))
pc = ue.call(pawn, "GetController").get("result")
pc = pc.get("address") if isinstance(pc, dict) else pc
if pc: print(ue.call(pc, "SetControlRotation", {"NewRotation": rot}))
print("James now faces", ue.call(pawn, "K2_GetActorRotation").get("result"))
