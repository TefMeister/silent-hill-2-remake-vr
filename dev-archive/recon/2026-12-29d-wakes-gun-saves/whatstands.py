"""whatstands.py [seconds=20] : every mannequin and every spawner of the general class in the world: alive, awake, where, and does it move? For the Vanilla test (nothing of ours runs there). [SH2-149 step 7]"""
import sys, time, mq
AT = {"x": -10055, "y": 30815, "z": 106}
def look():
    out = []
    for x in mq.of("/Script/Mai.MaiSpawner", "Monster_SP_C"):
        p = mq.loc(x["address"])
        if isinstance(p, dict) and mq.dist(p, AT) < 300:
            f = mq.call(x["address"], "GetSpawnedActor"); out.append(("spawner", x["address"], p, "figure " + str(f.get("className") if isinstance(f, dict) else f)))
    for c, n, a in mq.find("Mannequin_CH_C", 40):
        if "Default__" in n or c != "Mannequin_CH_C": continue
        p = mq.loc(a); k = mq.call(a, "GetController"); h = mq.field(a, "MaiHealth"); ctl = k["address"] if isinstance(k, dict) else None
        out.append(("figure", a, p, "health %s dead %s | mind running %s doing %s" % (mq.field(h["address"], "_Health") if isinstance(h, dict) else None, mq.call(a, "IsDead"), mq.call(ctl, "IsBehaviorTreeRunning") if ctl else None, mq.call(ctl, "TopBehaviorName") if ctl else None)))
    return out
secs = float(sys.argv[1]) if len(sys.argv) > 1 else 20
j = mq.james(); print("James", mq.loc(j)); a = look(); time.sleep(secs); b = look()
for t, l in (("now", a), ("%.0f s later" % secs, b)):
    print("==", t, "nothing of a mannequin here" if not l else "")
    for k in l: print("  ", k)
