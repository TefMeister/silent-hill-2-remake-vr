"""chase.py <none|SetArchEnemy|SetForcedEnemy|ForceChase> ... : woken near the gun, then the game's own call that names its enemy; 6 s of what it does. [SH2-149]"""
import os, sys, time, mq, trial as t
def awake():
    for x in mq.of("/Script/Mai.MaiSpawner", "Monster_SP_C"):
        f = mq.call(x["address"], "GetSpawnedActor"); k = mq.call(f["address"], "GetController") if isinstance(f, dict) else None
        if isinstance(k, dict): return f["address"], k["address"]
for how in sys.argv[1:]:
    t.fresh("near:PL-002:150"); m = t.mark(); t.head(90.0); hurt0 = sum("health was" in l for l in open(os.path.expandvars(r"%LOCALAPPDATA%/Temp/guard.log")))
    for y in range(30460, 30700, 40):
        t.james(-9985, y); time.sleep(0.4)
        if t.wait("WOKEN", 0.05, m): break
    f, c = awake(); j = mq.james(); t0 = time.time()
    if how == "ForceChase": r = mq.call(c, how, {"enemy": j, "clearWhenPerceived": True})
    elif how != "none": r = mq.call(c, how, {"enemy": j})
    else: r = "-"
    seen = []; first = None
    while time.time() - t0 < 6:
        b = mq.call(c, "TopBehaviorName")
        if not seen or seen[-1][1] != b: seen.append((round(time.time() - t0, 1), b))
        if first is None and sum("health was" in l for l in open(os.path.expandvars(r"%LOCALAPPDATA%/Temp/guard.log"))) > hurt0: first = round(time.time() - t0, 1)
        time.sleep(0.1)
    e = mq.call(c, "GetArchEnemy")
    print("%-15s answer %s | %s | arch enemy %s | first hit on James after %s s" % (how, r, seen, e.get("className") if isinstance(e, dict) else e, first), flush=True)
t.head(-90.0); t.james(-9965.0, 30240.0); t.cmd("reset")
