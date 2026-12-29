"""afterdeath.py : James is about to die to PL-001: waits for it, then presses A (VR Bench) at the death screen until a new James is in play; what became of PL-001? [SH2-149 step 7]"""
import subprocess, sys, time, mq, trial as t, reload as r
j = mq.james(); m = t.mark(); t0 = time.time(); last = 0.0; n = j
while time.time() - t0 < 75:
    time.sleep(0.5)
    try: n = mq.james()
    except Exception: n = None
    if n and n != j and any("PL-001" in l and ("MADE" in l or "KILLED" in l) for l in t.since(m)): break
    if time.time() - t0 > 6 and time.time() - last > 5: subprocess.run([sys.executable, "../../tools/sim/press.py", "a", "0.3"], capture_output=True); last = time.time()
print("James %s -> %s after %.0f s" % (j, n, time.time() - t0)); time.sleep(3)
for l in t.since(m):
    if "PL-00" in l and "looked" not in l: print("  ", l[:200])
r.show("now"); print([l[:230] for l in t.cmd("status") if "PL-001" in l])
