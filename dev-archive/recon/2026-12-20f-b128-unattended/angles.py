import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-03b-graded-bar"))
import ue
mv = {o["fullName"].split(".")[-1]: o["address"] for o in ue.get("/api/explorer/objects_by_class?className=/Script/SHProto.SHDoorMovementBaseComponent&limit=50")["results"] if "FlowerShop" in o["fullName"]}
for k in range(int(sys.argv[1]) if len(sys.argv) > 1 else 1):
    print("%5.1f s" % (k * 2.0), {n: round(ue.call(a, "GetCurrentDoorAngle").get("result"), 1) for n, a in mv.items()}, flush=True)
    time.sleep(2.0)
