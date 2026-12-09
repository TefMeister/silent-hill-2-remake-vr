"""launch.py: start the game on the pretend headset (the mod's launcher, --sim --no-install) and stop at the main menu
(Enter through the warning only until the menu widget exists; never a blind Enter on the menu)."""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen"))
import pressrun as p

if __name__ == "__main__":
    subprocess.run([p.LAUNCHER, "play"] + (["--sim"] if "headset" not in sys.argv else []) + ["--no-install"], capture_output=True, timeout=300)
    t0 = time.time()
    while time.time() - t0 < 240 and not p.menu_up():
        if time.time() - t0 > 40 and not p.running(p.EXE): print("game gone before the menu"); sys.exit(1)
        try: p.key("enter", 0.2)
        except Exception: pass
        time.sleep(6)
    print("main menu:", p.menu_up(), "%.0f s" % (time.time() - t0), flush=True)
