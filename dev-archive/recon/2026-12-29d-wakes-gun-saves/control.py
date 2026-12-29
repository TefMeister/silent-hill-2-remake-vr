"""control.py : the same take (pad A) on a loose item of the GAME's own (the matchbox), from four sides: does our way of taking work at all? [SH2-149 step 6]"""
import json, time, urllib.request, mq, trial as t
def pad(): urllib.request.urlopen(urllib.request.Request(mq.B + "input/gamepad", data=json.dumps({"buttons": {"a": True}, "duration": 0.3}).encode(), headers={"Content-Type": "application/json"}), timeout=8)
j = mq.james(); bag = mq.field(j, "Items")["address"]
for row in ("EcFW_Matchbox", "HealthDrink"):
    its = [i["address"] for i in mq.of("/Script/SHProto.SHItemBase") if (mq.field(i["address"], "ItemData") or {}).get("RowName") == row]
    its = [i for i in its if isinstance(mq.loc(i), dict) and mq.dist(mq.loc(i), {"x": -10000, "y": 30700, "z": 100}) < 6000][:2]
    for it in its:
        p = mq.loc(it); n0 = mq.call(bag, "GetItemCount", {"ItemDataRowName": row}); got = False
        for dx, dy in ((60, 0), (-60, 0), (0, 60), (0, -60)):
            t.james(p["x"] + dx, p["y"] + dy, max(p["z"], 14) + 100); time.sleep(0.8); a = mq.loc(j)
            t.look_at(p["x"], p["y"], p["z"], {"x": a["x"], "y": a["y"], "z": a["z"]}); time.sleep(0.8)
            ic = mq.field(it, "InteractionIcon"); st = mq.field(ic["address"], "State") if isinstance(ic, dict) else None
            pad(); time.sleep(1.5); n = mq.call(bag, "GetItemCount", {"ItemDataRowName": row})
            print(row, "side", dx, dy, "James at %.0f %.0f %.0f" % (a["x"], a["y"], a["z"]), "icon", (st or {}).get("value"), "count", n0, "->", n, flush=True)
            if n != n0: got = True; break
        if got: break
t.head(-90.0); t.james(-9965.0, 30240.0)
