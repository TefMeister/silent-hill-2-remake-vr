"""drinkview.py <out.jpg> : no mannequin; James in front of the other desk, the drawer opened by A, both looked at; a picture of the open drawer with the drink; then is the drink offered (state 2) and does A take it. [SH2-198]"""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-29d-wakes-gun-saves")); sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/backstage"))
import backstage as b, mq, trial as t, aimmap as am
os.chdir(os.path.join(HERE, "..", "2026-12-29d-wakes-gun-saves")); OUT = sys.argv[1]
pid = int(subprocess.run(["tasklist", "/fi", "imagename eq SHProto-Win64-Shipping.exe", "/fo", "csv", "/nh"], capture_output=True, text=True).stdout.split('","')[1]); h = b.main_window(pid)
j = mq.james(); bag = mq.field(j, "Items")["address"]; own = lambda: mq.call(bag, "GetItemCount", {"ItemDataRowName": "HealthDrink"})
import math
RAW = {"y": 0.0, "p": 0.0}
def aim(x, y, z):
    """by what the look's own ray really does: the pretend head's zero is not the game's when James was turned"""
    for _ in range(9):
        v = am.ray(); ey = math.degrees(math.atan2(y - v[1], x - v[0]) - math.atan2(v[4], v[3])); ey = (ey + 180) % 360 - 180
        ep = math.degrees(math.atan2(z - v[2], math.hypot(x - v[0], y - v[1])) - math.asin(max(-1, min(1, v[5]))))
        if abs(ey) < 1.0 and abs(ep) < 1.0: break
        RAW["y"] -= ey; RAW["p"] = max(-85.0, min(85.0, RAW["p"] + ep)); t.raw_head(RAW["y"], RAW["p"]); time.sleep(0.35)
    return "off by %.1f / %.1f degrees" % (ey, ep)
am.aim = aim; t.raw_head(0.0, 0.0)
press = lambda k: subprocess.run([sys.executable, "../../tools/sim/press.py", k, "0.3"], capture_output=True)
t.lists(enemy=False); m = t.mark(); t.cmd("reset"); print((t.wait("PL-005 LIES", 12, m) or "NOT LAID")[-90:])
dr = [x["address"] for x in mq.of("/Script/Engine.Actor", "InteractiveOfficeDeskDoubleDrawer_01_A_BP_C", 6000) if mq.dist(mq.loc(x["address"]), {"x": -9612.5, "y": 30989.0, "z": 71.4}) < 5][0]
mesh = mq.field(dr, "Mesh")["address"]; at = lambda: mq.call(mesh, "K2_GetComponentLocation")
state = lambda: {k: (mq.field(q[2], "State") or {}).get("value") for k, q in am.near().items()}
t.james(float(sys.argv[2]) if len(sys.argv) > 2 else -9680.0, float(sys.argv[3]) if len(sys.argv) > 3 else 30985.0); time.sleep(0.8); print("aim", am.aim(-9598.6, 30989.0, 71.4), "James", mq.loc(j)); time.sleep(0.5); print("drawer at x %.1f, opened %s" % (at()["x"], mq.field(dr, "WasOpened")), state())
press("a"); time.sleep(2.5); print("after A: drawer at x %.1f, opened %s" % (at()["x"], mq.field(dr, "WasOpened")))
am.aim(-9605.0, 30981.5, 70.0); time.sleep(0.6); im = b.shot(h); im.convert("RGB").save(OUT, quality=92); print("picture of the drawer; offered:", state())
am.aim(-9605.0, 30981.5, 70.0); n = own()
for i in range(3):
    if own() != n: break
    press("a"); time.sleep(2.5); print("A: drinks %s -> %s, offered %s, drawer x %.1f" % (n, own(), state(), at()["x"]))
