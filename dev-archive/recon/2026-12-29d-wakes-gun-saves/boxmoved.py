"""boxmoved.py : from mannequin-room-door, the med box moved by PL-003, the mannequin off the list: what the game offers when James looks at the gun and at the box, the gun taken FIRST,
then the box opened and the syringe taken (X = Back out of a close-up), then a save and load: where the box stands. [SH2-198, SH2-151]"""
import os, subprocess, sys, time, mq, trial as t, aimmap as am, radio as r, sevens
def bag(): b = mq.field(mq.james(), "Items")["address"]; return {k: mq.call(b, "GetItemCount", {"ItemDataRowName": k}) for k in ("Pistol", "HandgunAmmo", "Syringe")}, isinstance(mq.field(b, "ItemExecutive"), dict)
def press(b="a", s="0.3"): subprocess.run([sys.executable, "../../tools/sim/press.py", b, s], capture_output=True); time.sleep(3.0)
def state(a): v = mq.field(mq.field(a, "InteractionIcon")["address"], "State"); return v.get("value") if isinstance(v, dict) else v
def box(): return [a for c, f, a in mq.find("ItemsContainer_FirstAidKit_BP_C_", 60) if c.startswith("ItemsContainer_FirstAidKit") and f.split("PersistentLevel.")[-1].count(".") == 0 and "Default__" not in f][0]
def stand(): t.raw_head(0.0); time.sleep(0.4); t.HEADING["yaw"] = r.yaw(mq.james()); t.james(-9990.0, 30690.0); time.sleep(0.8)
def step(name, x, y):
    if bag()[1]: press("x")
    n = am.near(); b = box(); am.aim(x, y, 95.0); time.sleep(0.8); st = {k: state(v[0]) for k, v in n.items()}; bs = state(b); press("a"); c = bag(); print("A on %s: offered (2) %s, box %s -> owns %s%s" % (name, st, bs, c[0], ", close-up" if c[1] else ""), flush=True)
if __name__ == "__main__":
    own = os.path.join(t.P, "sh2vr_places.txt")
    try:
        open(own, "w").write("\n".join(l for l in open(t.SHIPPED).read().splitlines() if not l.startswith("id=PL-001")) + "\n"); time.sleep(2.5); stand(); print("start", bag()[0], "box", {k: round(v) for k, v in mq.loc(box()).items()})
        step("the gun", -10045, 30692)
        for i in range(4):
            if bag()[0]["Syringe"]: break
            step("the box", -10048, 30750)
        if bag()[1]: press("x")
        m = t.mark(); sevens.trip(); time.sleep(1.5); print("after a save and a load: owns", bag()[0], "box", {k: round(v) for k, v in mq.loc(box()).items()}); print([l[:330][-150:] for l in t.since(m, "PL-003")])
    finally:
        if os.path.exists(own): os.remove(own)
