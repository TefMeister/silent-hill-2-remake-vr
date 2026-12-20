"""leaf.py <name-part>: a door leaf's place, turn, scale and local box (connector)."""
import os, sys, json
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
r = ue.get("/api/explorer/objects_by_class?className=/Script/Engine.StaticMeshComponent&limit=20000")
for o in r["results"]:
    if sys.argv[1] in o["fullName"] and o["fullName"].endswith(("Door", "LeftDoor", "RightDoor")):
        a = o["address"]
        print(o["fullName"][-70:])
        print("  T", json.dumps(ue.call(a, "K2_GetComponentToWorld").get("result")))
        print("  B", json.dumps(ue.call(a, "GetLocalBounds")))
        print("  up", ue.call(a, "GetUpVector").get("result"), "fwd", ue.call(a, "GetForwardVector").get("result"), "right", ue.call(a, "GetRightVector").get("result"))
