"""reload.py [mark=N] [noghost] [spawned=N] : the game's own ReloadGame (it saves the state and comes back from it, no restart) after our spawner was changed as said;
then what stands on the spawner. For "which field makes the game fill it again?" [SH2-149 step 7]"""
import json, sys, time, urllib.request, mq, trial as t
AT = {"x": -10055, "y": 30815, "z": 106}
def spawners(): return [x["address"] for x in mq.of("/Script/Mai.MaiSpawner", "Monster_SP_C") if isinstance(mq.loc(x["address"]), dict) and mq.dist(mq.loc(x["address"]), AT) < 10]
def show(w):
    for s in spawners():
        r = mq.field(s, "MaiReincarnation"); f = mq.call(s, "GetSpawnedActor")
        print("  %s: spawner %s _Spawned %s _AutoSpawn %s _Enabled %s mark %s | figure %s" % (w, s, mq.field(s, "_Spawned"), mq.field(s, "_AutoSpawn"), mq.field(s, "_Enabled"), mq.field(r["address"], "_OverridenMaxNumber") if isinstance(r, dict) else r, (f.get("className"), f["address"], mq.call(f["address"], "IsDead")) if isinstance(f, dict) else f))
def put(a, n, v):
    r = urllib.request.Request(mq.B + "explorer/field", data=json.dumps({"address": a, "fieldName": n, "value": v}).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=10)).get("success", "?")
if __name__ == "__main__":
    a = dict(x.split("=") for x in sys.argv[1:] if "=" in x); show("before")
    for s in spawners():
        if "noghost" in sys.argv:
            f = mq.call(s, "GetSpawnedActor")
            if isinstance(f, dict): mq.call(f["address"], "K2_DestroyActor"); print("  ghost taken away")
        if "mark" in a: print("  mark:", put(mq.field(s, "MaiReincarnation")["address"], "_OverridenMaxNumber", int(a["mark"])))
        if "spawned" in a: print("  _Spawned:", put(s, "_Spawned", int(a["spawned"])))
    show("changed"); gi = [x["address"] for x in mq.of("/Script/SHProto.SHGameInstance")]; print("  game instance", gi[:3])
    j = mq.james(); m = t.mark(); t0 = time.time(); print("  ReloadGame:", mq.call(gi[0], "ReloadGame", {"bSaveOnDisk": False, "Title": "sh2-149", "GrabScreenShot": False, "Movie": None, "UnskipableLen": 0.0}))
    n = None
    while time.time() - t0 < 80:
        time.sleep(1.0)
        try: n = mq.james()
        except Exception: continue
        if n and n != j and any("PL-001" in l and ("KILLED" in l or "MADE" in l or "NOT made" in l) for l in t.since(m)): break
    print("  back after %.0f s: James %s -> %s" % (time.time() - t0, j, n)); time.sleep(1.5); show("after")
    for l in t.since(m):
        if "PL-00" in l: print("   ", l[:210])
