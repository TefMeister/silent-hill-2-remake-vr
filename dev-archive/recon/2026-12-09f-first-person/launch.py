"""launch.py: start the game (the mod's launcher, --no-install) and stop at the main menu
(Enter through the warning only until the menu widget exists; never a blind Enter on the menu).

    python launch.py          the REAL headset (the plain default since 2026-12-18)
    python launch.py sim      the pretend headset (the OpenXR Simulator): unattended runs say this word

Until 2026-12-18 it was the other way round (pretend unless the word `headset` was given), and an evening start with
Tefa in the headset went to the pretend one by mistake. The first line printed says which one it is."""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen"))
import pressrun as p

if __name__ == "__main__":
    words = [w.lower() for w in sys.argv[1:]]
    unknown = [w for w in words if w not in ("sim", "headset")]
    if unknown or ("sim" in words and "headset" in words):
        print("launch.py: say nothing (the real headset) or sim (the pretend headset); got:", " ".join(sys.argv[1:])); sys.exit(2)
    sim = "sim" in words
    print("=== STARTING ON THE %s ===" % ("PRETEND HEADSET (sim)" if sim else "REAL HEADSET (say `sim` for the pretend one)"), flush=True)
    subprocess.run([p.LAUNCHER, "play"] + (["--sim"] if sim else []) + ["--no-install"], capture_output=True, timeout=300)
    t0 = time.time()
    while time.time() - t0 < 240 and not p.menu_up():
        if time.time() - t0 > 40 and not p.running(p.EXE): print("game gone before the menu"); sys.exit(1)
        try: p.key("enter", 0.2)
        except Exception: pass
        time.sleep(6)
    print("main menu:", p.menu_up(), "%.0f s" % (time.time() - t0), flush=True)
    # 2026-12-21: a real-headset start with the headset asleep runs flat and nobody notices (2026-12-20: 6 minutes;
    # 2026-12-21: again). UEVR writes a fresh log per start, so this line can only be from this start.
    if not sim and "XR_ERROR_FORM_FACTOR_UNAVAILABLE" in p.log_from(0):
        print("HEADSET NOT AVAILABLE: the game runs FLAT (asleep or not streaming). Close the game, wake the headset and"
              " connect Virtual Desktop, then start again; or start with `sim`.", flush=True)
        sys.exit(3)
