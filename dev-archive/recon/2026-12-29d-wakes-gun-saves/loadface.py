"""loadface.py : does a load keep James's direction? The right stick turns him, the game saves and loads itself (ReloadGame), his yaw before and after. Two directions. [SH2-200]"""
import subprocess, sys, time, mq, radio as r, sevens, trial as t
t.raw_head(0.0); time.sleep(0.5)
m = t.mark()
for secs, head in (("1.0", 0.0), ("0.6", 0.0), ("0.4", 35.0)):
    t.raw_head(head); subprocess.run([sys.executable, "stick.py", secs], capture_output=True, text=True); time.sleep(0.8); a = r.yaw(mq.james()); sevens.trip(); print("yaw %.0f before the save, %.0f after the load" % (a, r.yaw(mq.james())), flush=True)
t.raw_head(0.0)
for l in t.since(m, "after a load"): print(l[:230])
