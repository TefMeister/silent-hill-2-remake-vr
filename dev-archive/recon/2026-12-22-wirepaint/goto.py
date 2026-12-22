"""goto.py X Y [Z]: put James at a world spot through the connector (the real headset on the desk looks along world yaw
-15 from wherever he stands: move him so the thing to look at lies that way)."""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen")); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09f-first-person"))
import pressrun as p
ue = p.ue; pawn = ue.pawn()
ue.setloc(pawn, float(sys.argv[1]), float(sys.argv[2]), float(sys.argv[3]) if len(sys.argv) > 3 else 110.0); time.sleep(2.0)
print("James at", [round(v) for v in ue.loc(pawn)])
