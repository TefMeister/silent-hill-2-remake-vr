"""rounds.py <case> ... : a fresh mannequin (reset), then the case, then ReloadGame; which figure stands there? Cases: asleep, killed, asleep2 (two round trips), zeroguid [SH2-149 step 7]"""
import sys, time, mq, trial as t, reload as r
def guid(s): return mq.field(s, "Guid")
def fresh():
    t.head(-90.0); t.james(-9965.0, 30240.0); time.sleep(0.5); m = t.mark(); t.cmd("reset"); l = t.wait("PL-001 MADE", 14, m); print("   fresh:", (l or "NOT MADE")[14:75], "guid", [guid(s) for s in r.spawners()]); time.sleep(1.0)
def trip():
    gi = mq.of("/Script/SHProto.SHGameInstance")[0]["address"]; j = mq.james(); m = t.mark(); mq.call(gi, "ReloadGame", {"bSaveOnDisk": False, "Title": "sh2-149", "GrabScreenShot": False, "Movie": None, "UnskipableLen": 0.0}); t0 = time.time()
    while time.time() - t0 < 60:
        time.sleep(0.4)
        try: n = mq.james()
        except Exception: continue
        if n and n != j:
            for s in r.spawners():
                f = mq.call(s, "GetSpawnedActor")
                if s not in seen: seen.add(s); print("   first look at the spawner %s (%.1f s): figure %s guid %s" % (s, time.time() - t0, f.get("className") if isinstance(f, dict) else f, guid(s)))
            if any("PL-001" in l and ("KILLED" in l or "MADE" in l or "NOT made" in l) for l in t.since(m)): break
    time.sleep(0.5)
    for l in t.since(m):
        if "PL-001" in l and "waits" not in l: print("   ", l[14:120], "...", l[-150:] if "MADE" in l else "")
def shot(steps="shoot-only.txt"):
    import subprocess, killawake as k
    t.raw_head(0.0); bag = mq.field(mq.james(), "Items")["address"]; mq.call(bag, "CollectItem", {"ItemDataRowName": "HandgunAmmo", "ItemQuantity": 10, "AddNewItemFlag": False}); time.sleep(0.3)
    subprocess.run([sys.executable, "../../tools/sim/robot.py", "draw-reload.txt"], stdout=subprocess.DEVNULL); t.head(-90.0)
    m = t.mark(); JX, JY = -10040.0, 30560.0
    for y in range(30480, 30700, 40):
        t.james(-9985.0, float(y)); time.sleep(0.4)
        if t.wait("WOKEN", 0.05, m): break
    sp, f = k.figure(); t.raw_head(0.0); t.james(JX, JY); t.cmd("hit PL-001 185")
    p = subprocess.Popen([sys.executable, "../../tools/sim/robot.py", steps], stdout=subprocess.DEVNULL)
    while p.poll() is None:
        if not mq.call(f, "IsDead"): mq.call(f, "Teleport Monster", {"New Location": {"x": JX + 100, "y": JY + 15, "z": 106}, "New Rotation": {"x": 0, "y": 180, "z": 0}}); t.james(JX, JY)
        time.sleep(0.05)
    time.sleep(1.5); print("   shot:", k.body(f), "dead", mq.call(f, "IsDead"), "shots", sum("shot performed" in l for l in t.since(m, "sh2vr]"))); t.head(-90.0); t.james(-9965.0, 30240.0); time.sleep(0.5)
def watch(secs):
    t0 = time.time(); last = None
    while time.time() - t0 < secs:
        s = r.spawners(); f = mq.call(s[0], "GetSpawnedActor") if s else "no spawner"; b = f.get("className") if isinstance(f, dict) else f
        if b != last: print("   %.1f s after: %s" % (time.time() - t0, b)); last = b
        time.sleep(0.4)
seen = set()
for c in (sys.argv[1:] if __name__ == "__main__" else []):
    print("####", c); 
    if c != "again": fresh()
    if c == "killed": t.cmd("hit PL-001 500"); time.sleep(2.0)
    if c == "shot": shot()
    trip(); watch(6)
    if c == "asleep2": trip()
