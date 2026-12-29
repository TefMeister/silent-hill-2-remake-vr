"""dies.py : James (10 health) is killed by the woken PL-001; what stands there when the game has brought him back? [SH2-149 step 7]"""
import time, mq, guard_set as g, trial as t, reload as r
t.head(90.0); m = t.mark(); j = mq.james(); g.setf(mq.field(j, "Health")["address"], "HealthValue", 10.0)
for y in range(30480, 30700, 40):
    t.james(-9985.0, float(y)); time.sleep(0.4)
    if t.wait("WOKEN", 0.05, m): break
print((t.wait("WOKEN", 1, m) or "NOT WOKEN")[:120]); t0 = time.time(); n = j
while time.time() - t0 < 50:
    time.sleep(0.4)
    try: n = mq.james()
    except Exception: continue
    if n and n != j: break
print("a new James after %.0f s: %s" % (time.time() - t0, n != j)); t.wait("PL-001 MADE", 20, m); time.sleep(3)
for l in t.since(m):
    if "PL-00" in l and "looked" not in l: print("  ", l[:170])
r.show("now"); print([l[14:200] for l in t.cmd("status") if "PL-001" in l])
