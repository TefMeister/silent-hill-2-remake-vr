"""drinkagain.py <out.jpg> : the drawer is open already (drinkview.py did it): Back out of the game's look at the drink, is it in the bag; then it is laid anew, both hands held out of the view,
a picture of the open drawer from above, then A and Back as a player does it. [SH2-198]"""
import math, os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-29d-wakes-gun-saves")); sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/backstage"))
import backstage as b, mq, trial as t, aimmap as am
os.chdir(os.path.join(HERE, "..", "2026-12-29d-wakes-gun-saves")); OUT = sys.argv[1]
pid = int(subprocess.run(["tasklist", "/fi", "imagename eq SHProto-Win64-Shipping.exe", "/fo", "csv", "/nh"], capture_output=True, text=True).stdout.split('","')[1]); h = b.main_window(pid)
j = mq.james(); bag = mq.field(j, "Items")["address"]; own = lambda: mq.call(bag, "GetItemCount", {"ItemDataRowName": "HealthDrink"})
press = lambda k: subprocess.run([sys.executable, "../../tools/sim/press.py", k, "0.3"], capture_output=True)
state = lambda: {k: (mq.field(q[2], "State") or {}).get("value") for k, q in am.near().items()}
if "fresh" not in sys.argv: print("before Back: drinks", own()); press("x"); time.sleep(1.5); print("after Back: drinks", own())
if own(): mq.call(bag, "RemoveItem", {"ItemDataRowName": "HealthDrink", "ItemQuantity": own(), "RemoveNewItemFlag": False}); time.sleep(0.5)
m = t.mark(); t.cmd("reset"); l = t.wait("item HealthDrink x1, put at", 12, m); print(l[l.find("put at"):][:60] if l else "NOT LAID")
RAW = {"y": 0.0, "p": 0.0}; t.raw_head(0.0, 0.0); time.sleep(0.4)
def aim(x, y, z):
    for _ in range(9):
        v = am.ray(); ey = math.degrees(math.atan2(y - v[1], x - v[0]) - math.atan2(v[4], v[3])); ey = (ey + 180) % 360 - 180
        ep = math.degrees(math.atan2(z - v[2], math.hypot(x - v[0], y - v[1])) - math.asin(max(-1, min(1, v[5]))))
        if abs(ey) < 1.0 and abs(ep) < 1.0: break
        RAW["y"] -= ey; RAW["p"] = max(-85.0, min(85.0, RAW["p"] + ep)); t.raw_head(RAW["y"], RAW["p"]); time.sleep(0.35)
    return "%.1f / %.1f degrees off" % (ey, ep)
wm = [x["address"] for x in mq.of("/Script/SHProto.SHWeaponManageCmbSubcomp") if "SHCharacterPlay_BP_C_" in x["fullName"]][0]; mq.call(wm, "RequestUnequipWeapon", {"bInstant": True})
away = os.path.join(HERE, "drinkagain-steps.txt"); open(away, "w").write("6.0 R=0.35,0.9,0.75,0,-60,0 L=-0.35,0.9,0.75,0,-60,0\n"); hold = subprocess.Popen([sys.executable, "../../tools/sim/robot.py", away], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
t.james(-9655.0, 30972.0); time.sleep(0.8); print("aim", aim(-9605.0, 30981.5, 70.0), state()); time.sleep(0.5); b.shot(h).convert("RGB").save(OUT, quality=93); hold.wait()
aim(-9605.0, 30981.5, 70.0); print("offered", state()); press("a"); time.sleep(2.5); print("after A: drinks", own()); press("x"); time.sleep(1.5); print("after Back: drinks", own())
