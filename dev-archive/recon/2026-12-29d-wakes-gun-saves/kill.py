"""kill.py : the sleeping mannequin killed with the game's own Kill Monster (no damage type handed over), then what is read of it. [SH2-149]"""
import mq, spawner, time, json
sp = spawner.ours(); f = mq.call(sp, "GetSpawnedActor")["address"]; h = mq.field(f, "MaiHealth")["address"]
print("before: health", mq.field(h, "_Health"), "IsDead", mq.call(f, "IsDead"))
print("Kill Monster:", mq.call(f, "Kill Monster", {"Source Location": {"X": -9985.0, "Y": 30640.0, "Z": 111.0}}))
for i in range(8):
    time.sleep(1); g = mq.call(sp, "GetSpawnedActor")
    print(i + 1, "s: health", mq.field(h, "_Health"), "dead", mq.call(f, "IsDead"), "spawner's figure", (g or {}).get("address") if isinstance(g, dict) else g, "_Spawned", mq.field(sp, "_Spawned"), "enabled", mq.field(sp, "_Enabled"))
