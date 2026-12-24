"""spot.py X Y Z [YAW] [OUT.jpg]: put James at a place, wait 6 s for the street to settle, take both eyes' picture."""
import os, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-03b-graded-bar")); sys.path.insert(0, os.path.join(H, "..", "..", "tools"))
import ue, lookat
x, y, z = map(float, sys.argv[1:4]); p = ue.pawn()
ue.setloc(p, x, y, z); time.sleep(6)
print("James at", ue.loc(p), flush=True)
lookat.shot(jpg=os.path.join(H, sys.argv[4]) if len(sys.argv) > 4 else None)
