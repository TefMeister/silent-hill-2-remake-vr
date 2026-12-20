"""pair.py LEAF F N: AddPhysicForce(F) N times on one flower-shop leaf (Left/Right); print both angles every 0.25 s for 3 s."""
import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-03b-graded-bar"))
import ue
mv = {o["fullName"].split(".")[-1]: o["address"] for o in ue.get("/api/explorer/objects_by_class?className=/Script/SHProto.SHDoorMovementBaseComponent&limit=50")["results"] if "FlowerShop" in o["fullName"]}
ang = lambda: {n[:1]: round(ue.call(a, "GetCurrentDoorAngle").get("result"), 1) for n, a in mv.items()}
leaf, F, n = sys.argv[1], float(sys.argv[2]), int(sys.argv[3])
tgt = mv[leaf + "DoorMovement"]
print("before", ang(), flush=True)
t0 = time.time()
for i in range(n): ue.call(tgt, "AddPhysicForce", {"MoveForce": F}); time.sleep(0.02)
for k in range(12):
    print("%.2f s" % (time.time() - t0), ang(), flush=True); time.sleep(0.25)
