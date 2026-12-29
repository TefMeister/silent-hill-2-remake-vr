"""nameless.py : in Vanilla, every pickup within 1.5 m of the desk: its row, its model, its icon while James looks at it from in front; then one press of A: does anything happen? [SH2-151 step 7]"""
import subprocess, sys, time, mq, trial as t, reload as r
r.show("spawner"); j = mq.james(); bag = mq.field(j, "Items")["address"]; D = {"x": -10045, "y": 30690, "z": 92}
bagged = lambda: {x["ItemRowName"]: x["Quantity"] for x in mq.field(bag, "CollectedItems")}
def near(): return [i["address"] for i in mq.of("/Script/SHProto.SHItemBase") if isinstance(mq.loc(i["address"]), dict) and mq.dist(mq.loc(i["address"]), D) < 150]
def row(a): return (mq.field(a, "ItemData") or {}).get("RowName") if isinstance(mq.field(a, "ItemData"), dict) else None
def icon(a):
    i = mq.field(a, "InteractionIcon"); return (mq.field(i["address"], "State") or {}).get("value") if isinstance(i, dict) else i
for a in near(): print(row(a), {k: round(v) for k, v in mq.loc(a).items()}, "hidden", mq.field(a, "bHidden"), "icon", icon(a))
t.james(-10000.0, 30690.0); time.sleep(0.5); before = bagged()
for a in near():
    if str(row(a)) not in ("None", ""): continue
    p = mq.loc(a); t.look_at(p["x"], p["y"], p["z"]); time.sleep(1.2); print("NAMELESS looked at: icon", icon(a), "| the others:", {str(row(b)): icon(b) for b in near() if b != a})
    for i in range(3):
        subprocess.run([sys.executable, "../../tools/sim/press.py", "a", "0.3"], capture_output=True); time.sleep(2.5); ex = mq.field(bag, "ItemExecutive"); print("  A %d: bag changed: %s | close-up %s | icon %s" % (i + 1, {k: v for k, v in bagged().items() if before.get(k) != v}, ex.get("className") if isinstance(ex, dict) else "no", icon(a) if a in near() else "gone"))
        if isinstance(ex, dict): subprocess.run([sys.executable, "../../tools/sim/press.py", "x", "0.3"], capture_output=True); time.sleep(2.0); print("  X: bag", {k: v for k, v in bagged().items() if before.get(k) != v})
