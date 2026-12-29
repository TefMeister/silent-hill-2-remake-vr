"""door.py : the whole shipped line, James at the door 2 minutes: looking at the doorway, the room and the floor by turns. It must stay asleep. Two minutes is the plan's own number (SH2-149 step 4)."""
import time, trial as t
t.head(-90.0); t.james(-9965.0, 30240.0); time.sleep(0.4); t.lists(); m = t.mark(); t.cmd("reset"); print((t.wait("PL-001 MADE", 12, m) or "NOT MADE")[:90], flush=True); m = t.mark(); t0 = time.time(); i = 0
while time.time() - t0 < 121:
    t.head((90.0, 70.0, 110.0, 90.0, -90.0)[i % 5], (0.0, -20.0, 0.0, -45.0, 0.0)[i % 5]); i += 1; time.sleep(4)
print("woken:", t.wait("WOKEN", 0.1, m))
for l in t.cmd("status"): print(l[:260])
n = [l for l in t.since(m) if "is looked at" in l]; print(len(n), "looks;", *[l[:230] for l in n[:4]], sep="\n  ")
