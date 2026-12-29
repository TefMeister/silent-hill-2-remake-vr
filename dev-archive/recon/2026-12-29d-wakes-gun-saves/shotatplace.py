"""shotatplace.py <slot> : the SHIPPED list: PL-001 made at its own place, woken by nearness, weakened, brought before the robot's gun and shot dead with real bullets; then the game's own save. [SH2-149 step 7]"""
import subprocess, sys, time, mq, trial as t, killawake as k
JX, JY = -10040.0, 30560.0
bag = mq.field(mq.james(), "Items")["address"]; mq.call(bag, "CollectItem", {"ItemDataRowName": "HandgunAmmo", "ItemQuantity": 10, "AddNewItemFlag": False}); t.raw_head(0.0); t.james(-9965.0, 30240.0); time.sleep(0.5)
print(subprocess.run([sys.executable, "../../tools/sim/robot.py", "reload.txt"], capture_output=True, text=True).stdout.strip().splitlines()[-1:], "carried after the reload", mq.call(bag, "GetItemCount", {"ItemDataRowName": "HandgunAmmo"}))   # reload at the door, where it does not wake
t.head(-90.0); t.james(-9965.0, 30240.0); t.lists(); m = t.mark(); t.cmd("reset"); print((t.wait("PL-001 MADE", 12, m) or "NOT MADE")[:80]); time.sleep(1.4); m = t.mark()
for y in range(30480, 30700, 40):
    t.james(-9985.0, float(y)); time.sleep(0.4)
    if t.wait("WOKEN", 0.05, m): break
print((t.wait("WOKEN", 1, m) or "NOT WOKEN")[:200]); sp, f = k.figure(); hp = lambda: mq.field(mq.field(f, "MaiHealth")["address"], "_Health")
t.raw_head(0.0); t.james(JX, JY); t.cmd("hit PL-001 185"); print("weakened to", hp())
r = subprocess.Popen([sys.executable, "../../tools/sim/robot.py", "shoot-only.txt"], stdout=subprocess.DEVNULL)
t0 = time.time()
while r.poll() is None:
    if not mq.call(f, "IsDead"): mq.call(f, "Teleport Monster", {"New Location": {"x": JX + 100, "y": JY + 15, "z": 106}, "New Rotation": {"x": 0, "y": 180, "z": 0}})
    time.sleep(0.08)
time.sleep(2.0); print("health", hp(), "dead", mq.call(f, "IsDead"), "|", k.body(f))
for l in t.since(m, "sh2vr]"):
    if any(w in l for w in ("shot performed", "KILLED")): print("  ", l[:150])
t.head(-90.0); t.james(-9965.0, 30240.0); time.sleep(1.0); gs = [a for c, n, a in mq.find("Default__GameBaseStatics", 5)][0]
if mq.call(f, "IsDead"): mq.call(gs, "MakeFullSave", {"WorldContextObject": mq.james(), "SlotIndex": int(sys.argv[1]), "Title": "sh2-149 shot dead", "GrabScreenShot": False, "AllowAsyncOperation": False}); time.sleep(2); print("saved in slot", sys.argv[1])
sys.exit(0 if mq.call(f, "IsDead") else 1)
