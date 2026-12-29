"""watch.py <secs> : the placed mannequin (figure.txt), one line at every change: behaviour, enemy, attacking, distance to James, health, danger. [SH2-149]"""
import sys, time, mq
a, c = open("figure.txt").read().split(); j = mq.james()
en = mq.of("/Script/SHProto.SHEnemiesManageCmbSubcomp", "SHCharacterPlay")[-1]["address"]
hj = mq.field(j, "Health")["address"]; hm = mq.field(a, "MaiHealth")["address"]
last = None; end = time.time() + float(sys.argv[1]); t0 = time.time()
while time.time() < end:
    p, q = mq.loc(a), mq.loc(j)
    e = mq.call(c, "GetArchEnemy"); f = mq.call(c, "GetFightingEnemy")
    now = (mq.call(c, "TopBehaviorName"), (e or {}).get("className") if isinstance(e, dict) else e, (f or {}).get("className") if isinstance(f, dict) else f, mq.field(a, "attackStage").get("value") if isinstance(mq.field(a, "attackStage"), dict) else None,
           round(mq.dist(p, q) / 50) * 50 if isinstance(p, dict) else None, mq.field(hm, "_Health"), mq.call(hj, "GetHealthValue"), mq.call(en, "IsInDanger"), mq.call(en, "HasAnyEnemyAggro"), mq.field(a, "IsRdyForAmbush"))
    if now != last: last = now; print("%5.1f s  behaviour %s | arch enemy %s | fighting %s | attack stage %s | %s cm from James | its health %s | James %s | danger %s | aggro %s | ambush ready %s" % ((time.time() - t0,) + now), flush=True)
    time.sleep(0.25)
