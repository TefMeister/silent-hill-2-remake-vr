"""start2.py: start.py's way in, but it says what the load screen did and stops pressing Enter after 40 s."""
import os, subprocess, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
sys.path.insert(0, os.path.join(R, "2026-12-09d-b065-load-screen")); sys.path.insert(0, os.path.join(R, "2026-12-09f-first-person"))
import pressrun as p
if p.running(p.EXE): sys.exit("the game is already running")
r = subprocess.run([sys.executable, os.path.join(R, "2026-12-09f-first-person", "launch.py"), "sim"], capture_output=True, text=True)
print(r.stdout.strip()[-200:], flush=True)
if "main menu: True" not in r.stdout: sys.exit("no main menu")
time.sleep(10.0); p.key("enter", 2.0)
if not p.until(lambda: p.pawn() is not None, 120, 1.0): sys.exit("no pawn")
t = time.time(); pos = max(0, p.log_len() - 4000); n = 0
while time.time() - t < 40 and "load screen went away after" not in p.log_from(pos): p.key("enter", 1.5); n += 1
txt = p.log_from(pos)
print("enters %d in %.0f s; went away: %s" % (n, time.time() - t, "load screen went away after" in txt), flush=True)
for l in txt.splitlines():
    if "load screen" in l or "lightfresh" in l: print(l[:230])
