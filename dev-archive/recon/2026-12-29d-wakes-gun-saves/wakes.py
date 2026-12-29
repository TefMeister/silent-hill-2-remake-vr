"""wakes.py near|close|look|hurt|wall ... : each wake word alone (the list has only that word), from the door, James alive by guard.py. [SH2-149 steps 4, 5]"""
import sys, time, mq, trial as t
MAN, GUN = (-10055, 30815, 136), (-10050, 30670, 91)
def show(m, *words):
    for l in t.since(m):
        if any(w in l for w in words): print("     ", l[:330])
def steps(path, m, secs=0.7):
    for x, y in path:
        t.james(x, y); time.sleep(secs)
        l = t.wait("WOKEN", 0.05, m)
        if l: print("  at James %d %d:" % (x, y), l[:300]); return True
    print("  walked the whole path: still asleep"); return False
def fight(secs=5):
    c = None; seen = []
    for x in mq.of("/Script/Mai.MaiSpawner", "Monster_SP_C"):      # a removed spawner stays in the list for a minute: the one with a figure
        f = mq.call(x["address"], "GetSpawnedActor"); k = mq.call(f["address"], "GetController") if isinstance(f, dict) else None
        if isinstance(k, dict): c = k["address"]
    if not c: print("   no awake figure found"); return
    end = time.time() + secs
    while time.time() < end:
        b = mq.call(c, "TopBehaviorName")
        if not seen or seen[-1] != b: seen.append(b)
        time.sleep(0.2)
    print("   then it does:", seen)
for w in sys.argv[1:]:
    print("==", w, time.strftime("%H:%M:%S"))
    if w == "near":
        print("  ", (t.fresh("near:PL-002:150") or "NOT MADE")[:90]); m = t.mark()
        if steps([(-9965, y) for y in range(30400, 30700, 30)], m): fight()
    elif w == "close":
        print("  ", (t.fresh("close:100") or "NOT MADE")[:90]); m = t.mark()
        if steps([(-9985, y) for y in range(30500, 30800, 50)] + [(x, 30815) for x in range(-9930, -10000, -10)], m): fight()
    elif w == "look":
        print("  ", (t.fresh("look:2.5") or "NOT MADE")[:90]); m = t.mark()
        t.james(-9985, 30560); time.sleep(0.5); t.look_at(*MAN); t0 = time.time(); time.sleep(1.3); t.head(-90.0); print("   looked 1.3 s, now away for 4 s"); time.sleep(4)
        print("   still asleep:", not t.wait("WOKEN", 0.05, m)); t.look_at(*MAN); t1 = time.time()
        l = t.wait("WOKEN", 6, m); print("   looking again: woke after %.1f s: %s" % (time.time() - t1, l and l[:260])); show(m, "is looked at"); fight(3) if l else None
    elif w == "wall":
        print("  ", (t.fresh("look:2.5") or "NOT MADE")[:90]); m = t.mark()
        t.james(-9800, 30240); time.sleep(0.5); t.look_at(*MAN); time.sleep(6); print("   from behind the wall, 6 s: asleep:", not t.wait("WOKEN", 0.05, m)); show(m, "is looked at", "WOKEN")
        t.head(-90.0); t.james(-9965, 30240); time.sleep(0.5); m = t.mark(); t.look_at(*GUN); time.sleep(6); print("   from the door, looking at the GUN for 6 s: asleep:", not t.wait("WOKEN", 0.05, m)); show(m, "is looked at", "WOKEN")
    elif w == "hurt":
        print("  ", (t.fresh("hurt") or "NOT MADE")[:90]); m = t.mark(); t.james(-9985, 30600); time.sleep(0.5)
        for l in t.cmd("hit PL-001 40"): print("     ", l[:260])
        fight(4)
t.head(-90.0); t.james(-9965.0, 30240.0)
