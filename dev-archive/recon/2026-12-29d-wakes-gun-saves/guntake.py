"""guntake.py [a|call|notify] ... : James at the desk, the mannequin kept off its wake words, looking at the gun; what the ray sees, then each way of taking it in turn until he owns it. Needs VR Bench on before the start for `a`. [SH2-151]"""
import subprocess, sys, time, mq, trial as t
GUN = (-10045.0, 30692.0, 92.0); PRESS = "../../tools/sim/press.py"
j = mq.james(); bag = mq.field(j, "Items")["address"]
def own(): return {r: mq.call(bag, "GetItemCount", {"ItemDataRowName": r}) for r in ("Pistol", "HandgunAmmo")}
def check(*a): print(subprocess.run([sys.executable, "takecheck.py", *a], capture_output=True, text=True, encoding="utf-8").stdout.rstrip())
print("list:", (t.lists("") or "")[:60]); m = t.mark(); t.cmd("reset"); print((t.wait("PL-002 LIES", 12, m) or "PL-002 NOT LAID")[:330])
t.james(-10005.0, 30680.0); time.sleep(0.6); t.look_at(*GUN); time.sleep(1.0); print("before", own()); check()
for how in sys.argv[1:] or ["a"]:
    m = t.mark(); print("== take by", how)
    if how == "a": subprocess.run([sys.executable, PRESS, "rt", "0.3"], capture_output=True); time.sleep(0.5); print(subprocess.run([sys.executable, PRESS, "a", "0.4"], capture_output=True, text=True).stdout.strip())
    elif how == "call": check("try")
    elif how == "notify":
        st = [a for c, f, a in mq.find("Default__SHItemsStatics", 5)][0]; print("RequestCollectItemWithNotify:", mq.call(st, "RequestCollectItemWithNotify", {"WorldContextObject": j, "RowName": "Pistol"}))
    last = own()
    for i in range(24):
        now = own()
        if now != last: print("  %4.1f s" % (i * 0.25), now); last = now
        if now["Pistol"] and now["HandgunAmmo"]: break
        time.sleep(0.25)
    for l in t.since(m, "sh2vr]"):
        if any(w in l for w in ("pressed", "places: PL-002", "places: PL-001", "holsters: equipped", "cutscreen")): print("   ", l[:260])
    if last["Pistol"]: print("James OWNS it", last); break
check()
