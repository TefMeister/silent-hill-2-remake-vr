"""takeall.py : A at the desk (X = Back when the game shows its close-up), up to 6 presses, each time what was looked at and what James owns after it. [SH2-151]"""
import subprocess, sys, time, mq, trial as t, aimmap as am
j = mq.james(); bag = mq.field(j, "Items")["address"]; S = [a for c, f, a in mq.find("Default__GameplayStatics", 5)][0]
own = lambda: {r: mq.call(bag, "GetItemCount", {"ItemDataRowName": r}) for r in ("Syringe", "Pistol", "HandgunAmmo")}
t.james(-10000.0, 30690.0); time.sleep(0.4); print("start", own())
for i in range(6):
    if own()["HandgunAmmo"]: break
    close = isinstance(mq.field(bag, "ItemExecutive"), dict); key = "x" if close else "a"
    if not close: am.aim(-10045.0, 30692.0, 92.0)
    n = am.near(); st = {k: (mq.field(q[2], "State") or {}).get("value") for k, q in n.items()}; m = t.mark(); t0 = time.time()
    subprocess.run([sys.executable, "../../tools/sim/press.py", key, "0.3"], capture_output=True); time.sleep(3.5)
    ex = mq.field(bag, "ItemExecutive"); print(key, "press %d: looked at %s -> %s | close-up running: %s" % (i + 1, st, own(), ex.get("className") if isinstance(ex, dict) else "no"), flush=True)
    for l in t.since(m, "sh2vr]"):
        if "places: PL-002" in l or "cutscreen" in l: print("     ", l[:240])
