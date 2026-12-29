"""put.py x y z yaw [awake] : ONE mannequin in the room, by a borrowed spawner (the look of SH2-149, 2026-12-29).
The opening cutscene's used-up Lying Figure spawner (LyingFigure_SP_C_0) is pointed at the mannequin's class and controller
(the connector cannot hand over a class, so the two pointers are written; its list of variants is emptied), switched on, and
asked for one figure (SpawnSingle). The figure is put to sleep at once (DisableBehaviorTree) unless `awake`, and moved to the place.
Writes figure.txt (figure, controller). Throwaway save only; the health guard (guard.py) must run."""
import json, struct, sys, time, urllib.request, mq
def poke(addr, raw):
    r = urllib.request.Request(mq.B + "explorer/memory", data=json.dumps({"address": hex(addr), "bytes": raw.hex()}).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=6)).get("ok")
def cls(path): return mq.get("explorer/type", typeName="BlueprintGeneratedClass " + path)["address"]
x, y, z, yaw = map(float, sys.argv[1:5]); awake = "awake" in sys.argv
sp = [s for s in mq.of("/Script/Mai.MaiSpawner") if "LyingFigure_SP_C_0" in s["fullName"]][0]["address"]
t = mq.get("explorer/type", typeName="BlueprintGeneratedClass /Game/Game/AI/Characters/LyingFigure/LyingFigure_FW/Cine/LyingFigure_SP_FW_CineA.LyingFigure_SP_FW_CineA_C")
off = {f["name"]: f["offset"] for f in t["fields"]}
ch, ai = cls("/Game/Game/AI/Characters/Mannequin/Mannequin_CH.Mannequin_CH_C"), cls("/Game/Game/AI/Characters/Mannequin/Mannequin_AI.Mannequin_AI_C")
b = int(sp, 16)
print("pointers written:", poke(b + off["_ActorToSpawn"], struct.pack("<Q", int(ch, 16))), poke(b + off["_AIControllerClass"], struct.pack("<Q", int(ai, 16))), poke(b + off["_SpawnVariants"] + 8, struct.pack("<i", 0)))
mq.call(sp, "SetActive", {"Active": True})
e = mq.call(sp, "SpawnSingle")
if not (isinstance(e, dict) and e.get("address")): print("no figure:", e); sys.exit(1)
a = e["address"]; c = mq.call(a, "GetController")["address"]
if not awake: mq.call(c, "DisableBehaviorTree", {"Reason": "sh2vr"})
mq.call(a, "Teleport Monster", {"New Location": {"x": x, "y": y, "z": z}, "New Rotation": {"x": 0, "y": yaw, "z": 0}})
open("figure.txt", "w").write(a + " " + c)
print("figure", e.get("className"), a, "controller", c, "| mind", "ON" if awake else "off", "| at", mq.loc(a))
