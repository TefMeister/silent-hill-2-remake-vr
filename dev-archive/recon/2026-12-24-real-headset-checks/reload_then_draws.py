"""reload_then_draws.py [wait s]: from play: pause, MAIN MENU, YES, CONTINUE (pressrun.py's way), into play, wait, then
both-shoulders-hip.txt with modewatch beside it: does a gun come back by itself in the first seconds after a load? (F-560)"""
import os, subprocess, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
sys.path.insert(0, os.path.join(R, "2026-12-09d-b065-load-screen"))
import pressrun as p
wait = float(sys.argv[1]) if len(sys.argv) > 1 else 15.0
tag = sys.argv[2] if len(sys.argv) > 2 else "09"
p.key("escape", 1.5)
for _ in range(4): p.key("down", 0.4)
p.key("enter", 1.5); p.key("left", 0.6); p.key("enter", 1.0)
print("main menu:", p.until(lambda: p.pawn() is None, 60, 0.5), flush=True)
p.until(p.menu_up, 40, 1.0); time.sleep(3)
p.key("enter", 2.0)
r = subprocess.run([sys.executable, "inplay.py"], cwd=os.path.join(R, "2026-12-09f-first-person"), capture_output=True, text=True)
print(r.stdout.strip()[-200:], flush=True)
if r.returncode: sys.exit(1)
time.sleep(wait)
sim = os.path.join(H, "..", "..", "tools", "sim")
m = subprocess.Popen([sys.executable, os.path.join(sim, "modewatch.py"), "24"], stdout=open(os.path.join(H, "mode-%s.log" % tag), "w"))
env = dict(os.environ, SH2_ROBOT_HEAD="real")
subprocess.run([sys.executable, os.path.join(sim, "play.py"), os.path.join(R, "2026-12-23f-b178-robot", "both-shoulders-hip.txt"), "out=" + os.path.join(H, "pictures")],
               env=env, stdout=open(os.path.join(H, "run-%s.log" % tag), "w"))
m.wait(); print("done", tag)
