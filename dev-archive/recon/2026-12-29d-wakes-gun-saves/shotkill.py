"""shotkill.py <steps file> [health taken first=150] : PL-001 put in front of the robot's gun (own list, wake=hurt), weakened, then shot with real bullets; how the body ends up. [SH2-149 step 7]"""
import re, subprocess, sys, time, os, mq, trial as t, killawake as k
def place(x, y, face, wake):
    t.lists(wake); own = os.path.join(t.P, "sh2vr_places.txt"); s = open(own, encoding="utf-8").read(); s = re.sub(r"(id=PL-001 .*?where=)\S+(\s+facing=)\S+", r"\g<1>%d,%d,106\g<2>%d" % (x, y, face), s); time.sleep(1.1); open(own, "w", encoding="utf-8").write(s); time.sleep(1.4)
JX, JY = -10040.0, 30560.0; t.raw_head(0.0); t.james(JX, JY); place(JX + 130, JY + 15, 180, "hurt"); m = t.mark(); t.cmd("reset"); print((t.wait("PL-001 MADE", 12, m) or "NOT MADE")[:80]); time.sleep(1.2)
def fig():
    for x in mq.of("/Script/Mai.MaiSpawner", "Monster_SP_C"):
        f = mq.call(x["address"], "GetSpawnedActor"); p = mq.loc(x["address"])
        if isinstance(f, dict) and isinstance(p, dict) and mq.dist(p, {"x": JX + 130, "y": JY + 15, "z": 106}) < 20: return f["address"]
f = fig(); hp = lambda: mq.field(mq.field(f, "MaiHealth")["address"], "_Health"); print("figure", mq.loc(f), "health", hp()); m = t.mark()
t.cmd("hit PL-001 %s" % (sys.argv[2] if len(sys.argv) > 2 else "150")); print("weakened to", hp())
r = subprocess.run([sys.executable, "../../tools/sim/robot.py", sys.argv[1]], capture_output=True, text=True); print(r.stdout.strip().splitlines()[-1:] )
for l in t.since(m, "sh2vr]"):
    if any(w in l for w in ("shot performed", "WOKEN", "KILLED", "drew", "fire: click")): print("  ", l[:170])
me = mq.field(f, "Mesh")["address"]
for s in (0.5, 2, 3): time.sleep(s); print("  health", hp(), "dead", mq.call(f, "IsDead"), "|", k.body(f), "| doing", k.top(f))
