"""enemyaway.py: every Lying Figure (any LyingFigure* character) frozen (tick off) and moved 70 m away along -y, so an
unattended run in the first-encounter room is not killed (2026-12-20: James died standing still there)."""
import os, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
n = 0
for o in ue.get("/api/explorer/objects_by_class?className=/Script/Engine.Character&limit=200")["results"]:
    if "Default__" in o["fullName"] or "LyingFigure" not in o["className"]: continue
    a = o["address"]; x, y, z = ue.loc(a)
    ue.call(a, "SetActorTickEnabled", {"bEnabled": False}); ue.setloc(a, x, y - 7000, z); n += 1
    print("frozen and moved:", o["className"], [round(v) for v in (x, y, z)], "->", [round(v) for v in ue.loc(a)])
print("enemies moved:", n)
