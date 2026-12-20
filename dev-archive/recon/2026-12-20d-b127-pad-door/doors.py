"""doors.py: list the door movement parts in the level with their leaf and where the leaf stands (connector)."""
import os, sys, json
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
r = ue.get("/api/explorer/objects_by_class?className=/Script/SHProto.SHDoorMovementBaseComponent&limit=50")
me = ue.loc(ue.pawn())
print("James at", me)
for o in r["results"]:
    if "Default__" in o["fullName"]: continue
    a = o["address"]
    mesh = ue.field(a, "ManagedDoorMesh")
    m = mesh.get("value") if isinstance(mesh, dict) else mesh
    maddr = m.get("address") if isinstance(m, dict) else m
    at = ue.call(maddr, "K2_GetComponentLocation").get("result") if maddr else None
    print(o["fullName"][:150], "| mesh", (m.get("fullName") if isinstance(m, dict) else m), "| at", at)
