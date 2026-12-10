"""pics.py: one picture of the armory for each sh2vr_shadowlamps.txt value (0 = every lamp's shadows, then N nearest)."""
import os, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-09d-b065-load-screen"))
import pressrun as p
HERE = os.path.dirname(os.path.abspath(__file__))
F = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/sh2vr_shadowlamps.txt")
for n in sys.argv[1:]:
    open(F, "w").write(n + "\n"); time.sleep(5.0)
    p.vb_sim.screenshot(os.path.join(HERE, "armory-keep-%s.png" % n)); print("picture keep", n, flush=True)
open(F, "w").write("0\n")
