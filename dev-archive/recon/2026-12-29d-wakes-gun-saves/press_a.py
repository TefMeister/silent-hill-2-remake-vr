"""press_a.py : the pretend controller's own A button (the simulator's controller file) at our gun, then at the game's matchbox; does the mod's button layer see it, and is the thing taken? [SH2-149 step 6]"""
import json, os, time, mq, trial as t
CMD = os.path.join(os.environ["LOCALAPPDATA"], "OpenXR-Simulator", "controller_pose_command.json")
def ctl(a):
    with open(CMD + ".tmp", "w") as f: json.dump({"hand": 1, "posX": 0.2, "posY": -0.4, "posZ": -0.3, "yaw": 0.0, "pitch": 0.0, "trigger": 0.0, "buttonA": a}, f)
    os.replace(CMD + ".tmp", CMD); end = time.time() + 2
    while os.path.exists(CMD) and time.time() < end: time.sleep(0.03)
    return not os.path.exists(CMD)
def log(): return open(os.path.join(t.P, "log.txt"), encoding="utf-8", errors="replace").read().splitlines()
j = mq.james(); bag = mq.field(j, "Items")["address"]
def go(row, x, y, z, jx, jy, jz=None):
    t.james(jx, jy) if jz is None else t.james(jx, jy, jz); time.sleep(0.8); a = mq.loc(j); t.look_at(x, y, z, a); time.sleep(0.8)
    n0 = mq.call(bag, "GetItemCount", {"ItemDataRowName": row}); k = len(log()); r = ctl(True); time.sleep(0.3); ctl(False); time.sleep(2.0)
    print(row, "file read by the simulator:", r, "| count", n0, "->", mq.call(bag, "GetItemCount", {"ItemDataRowName": row}), "| who holds it:", [mq.call(i["address"], "GetInteractingCharacter") for i in mq.of("/Script/SHProto.SHItemBase") if (mq.field(i["address"], "ItemData") or {}).get("RowName") == row and mq.dist(mq.loc(i["address"]), a) < 300], flush=True)
    for l in [l for l in log()[k:] if any(w in l.lower() for w in ("pressed", "interact", "cutscreen", "item", "weapon"))][:8]: print("    ", l[:220])
go("Pistol", -10045, 30692, 92, -10005, 30680)
go("EcFW_Matchbox", -9069, 34853, 0, -9069, 34913, 100)
