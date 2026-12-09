"""encounter.py [launch] SECONDS: the test of the build's own grabs-off on the scripted first-encounter Lying Figure.
launch = start the game on the pretend headset first (the mod's launcher), Enter to the main menu. Then: main menu,
Down twice to LOAD GAME (the picture is saved as enc-menu.png: check it), Enter, Enter on the top save ("First
Encounter"), through the press screen, then watch.py's count for SECONDS (James healed, the game unpaused), and
the plugin's grabsoff: and grabwatch: lines."""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen"))
import pressrun as p


def main(launch, secs):
    if launch:
        subprocess.run([p.LAUNCHER, "play", "--sim", "--no-install"], capture_output=True, timeout=300)
        t0 = time.time()
        while time.time() - t0 < 240 and not p.menu_up():
            try: p.key("enter", 0.2)
            except Exception: pass
            time.sleep(6)
        print("main menu:", p.menu_up(), "%.0f s" % (time.time() - t0), flush=True); time.sleep(8)
    import fresh, watch          # here, not at the top: watch's unpause helper asks the running game as it loads
    p.key("down", 0.8); p.key("down", 0.8)
    p.vb_sim.screenshot(os.path.join(HERE, "enc-menu.png"))
    p.key("enter", 2.5); p.key("enter", 2.0)
    if not p.until(lambda: p.pawn() is not None, 90, 1.0): print("no pawn"); return
    t = time.time(); pos = p.log_len()
    while time.time() - t < 60 and "load screen went away after" not in p.log_from(pos): p.key("enter", 1.5)
    print("in play %.0f s after the pawn, James at" % (time.time() - t), p.ue.loc(p.ue.pawn()), flush=True)
    es = fresh.enemies()
    if not es: print("no enemy"); return
    open(os.path.join(HERE, "enemy.txt"), "w").write(es[-1][0])
    watch.main(es[-1][0], secs, 0.0)
    with open(p.LOG, "r", errors="replace") as f:
        for l in f:
            if "grabsoff:" in l and ("tag" in l or "next attack" in l or "kind" in l or "NOT" in l): print("  " + l[26:300].rstrip())


if __name__ == "__main__":
    a = sys.argv[1:]
    main("launch" in a, float(a[-1]))
