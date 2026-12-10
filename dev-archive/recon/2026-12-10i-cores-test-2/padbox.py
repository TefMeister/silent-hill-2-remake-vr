"""padbox.py [look|clear]: the "Your controller has been disconnected" box. look: is it up, paused, the widget's own
functions (for a plugin that dismisses it by itself). clear: Enter ONLY while the box is up, then the pause menu's
ReturnToGame, then the engine's SetGamePaused(false) as the last resort; says what is left."""
import os, sys, time, json
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-09f-first-person", "2026-12-10d-less-to-draw"): sys.path.insert(0, os.path.join(R, d))
import pressrun as p, unpause, measure as m
ue = p.ue
def boxes():
    return [o for o in ue.get("/api/explorer/objects_by_class?className=/Script/GameBase.LostPadWidget&limit=10")["results"] if "Default__" not in o["fullName"]]
if sys.argv[1:] == ["clear"]:
    print("before: box", m.box_up(), "paused", unpause.paused())
    if m.box_up(): ue.post("/api/input/key", {"key": "enter", "eventType": "tap"}); time.sleep(1.5)
    for a in unpause.menu(): ue.call(a, "ReturnToGame")
    time.sleep(1.0)
    if unpause.paused(): ue.call(unpause.gs, "SetGamePaused", {"WorldContextObject": ue.pawn(), "bPaused": False}); time.sleep(0.5)
    print("after: box", m.box_up(), "paused", unpause.paused(), "menus", len(unpause.menu()))
else:
    for o in boxes():
        print(o["fullName"][:160], "| visible:", ue.call(o["address"], "IsVisible").get("result"))
        for path in ("/api/explorer/object?address=%s" % o["address"], "/api/explorer/type?typeName=/Script/GameBase.LostPadWidget"):
            try:
                d = ue.get(path); print(path.split("?")[0], json.dumps(d)[:1800])
            except Exception as e: print(path, "failed:", str(e)[:100])
        break
