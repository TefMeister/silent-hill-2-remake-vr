"""killawake.py [slot] : the shipped line; James walks to the desk, it wakes and comes; what it does for 6 s; then killed awake (hit), what the body does; then the game's own full save into <slot>. [SH2-149 step 7]"""
import os, sys, time, mq, trial as t
def figure():
    for x in mq.of("/Script/Mai.MaiSpawner", "Monster_SP_C"):
        p = mq.loc(x["address"]); f = mq.call(x["address"], "GetSpawnedActor")
        if isinstance(f, dict) and isinstance(p, dict) and mq.dist(p, {"x": -10055, "y": 30815, "z": 106}) < 10: return x["address"], f["address"]
    return None, None
def top(f):
    k = mq.call(f, "GetController"); return mq.call(k["address"], "TopBehaviorName") if isinstance(k, dict) else None
def body(f):
    me = mq.field(f, "Mesh")["address"]; pel = mq.call(me, "GetSocketLocation", {"InSocketName": "pelvis"}); hd = mq.call(me, "GetSocketLocation", {"InSocketName": "head"})
    return "at %s pelvis z %s head z %s ragdoll %s" % ({k: round(v) for k, v in mq.loc(f).items()}, round(pel["z"]) if isinstance(pel, dict) else pel, round(hd["z"]) if isinstance(hd, dict) else hd, mq.call(me, "IsAnySimulatingPhysics"))
if __name__ == "__main__":
    t.head(90.0); t.james(-9965.0, 30240.0); time.sleep(0.3); t.lists(); m = t.mark(); t.cmd("reset"); print((t.wait("PL-001 MADE", 12, m) or "NOT MADE")[:90]); time.sleep(1.5); m = t.mark()
    for y in range(30400, 30700, 40):
        t.james(-9985.0, float(y)); time.sleep(0.45)
        if t.wait("WOKEN", 0.05, m): break
    print(t.wait("WOKEN", 1, m)); sp, f = figure(); print("alive:", body(f)); hits = lambda: sum("health was" in l for l in open(os.path.expandvars(r"%LOCALAPPDATA%/Temp/guard.log"))); h0 = hits(); t0 = time.time(); seen = []; first = None
    while time.time() - t0 < 6:
        b = top(f)
        if not seen or seen[-1][1] != b: seen.append((round(time.time() - t0, 1), b))
        if first is None and hits() > h0: first = round(time.time() - t0, 1)
        time.sleep(0.15)
    print("it does:", seen, "| first blow on James after", first, "s")
    for l in t.cmd("hit PL-001 500"): print("  ", l[:260])
    for s in (1, 3, 4): time.sleep(s); print("  body:", body(f), "dead", mq.call(f, "IsDead"))
    for l in t.since(m): 
        if "KILLED" in l: print("  ", l[:260])
    if len(sys.argv) > 1:
        t.head(-90.0); t.james(-9965.0, 30240.0); time.sleep(1.0); gs = [a for c, n, a in mq.find("Default__GameBaseStatics", 5)][0]
        mq.call(gs, "MakeFullSave", {"WorldContextObject": mq.james(), "SlotIndex": int(sys.argv[1]), "Title": "sh2-149 killed awake", "GrabScreenShot": False, "AllowAsyncOperation": False}); time.sleep(2); print("saved in slot", sys.argv[1])
