"""doorbatch.py <out folder> <rounds> : the door test (shimrun.py) over many rounds, the states of sh2vr_bouncewipe.txt in a NEW ORDER each round. [ID SH2-082]
States: off twice (0 and 0b: the floor, and whether the place in the order matters), level 3, each of the six ray-side pictures alone, and one full-size picture
alone as a control (FastUpdateMode: level 1 looked like off). The game must be in play on the REAL headset lying still (start.py, saveswap). Each pass: the state is
written, 9 s pass, shimrun.py leads James through the door once. Every pass's line is appended to <out folder>/passes.txt as "round n <state> ...";
read with doorsum.py. The switch file is taken away at the end. Never in a person's own game: it moves James."""
import os
import random
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SHIM = os.path.join(HERE, "..", "2026-12-30-shimmer")
PROFILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
SWITCH = os.path.join(PROFILE, "sh2vr_bouncewipe.txt")
STATES = ["0", "0b", "3", "TraceRadiance", "TraceHit", "BRDFProbabilityDensityFunction", "LightingProbabilityDensityFunction", "RayInfosForTracing",
          "TileClassificationModes", "FastUpdateMode"]

if __name__ == "__main__":
    out, rounds = sys.argv[1], int(sys.argv[2])
    os.makedirs(out, exist_ok=True)
    rng = random.Random(20261231)
    try:
        for r in range(1, rounds + 1):
            order = STATES[:]
            rng.shuffle(order)
            for st in order:
                with open(SWITCH, "w") as f:
                    f.write(("0" if st == "0b" else st) + "\n")
                time.sleep(9)
                p = subprocess.run([sys.executable, os.path.join(SHIM, "shimrun.py"), os.path.join(out, "r%d-%s" % (r, st)), "1"], cwd=SHIM, capture_output=True, text=True)
                line = next((x for x in p.stdout.splitlines() if x.startswith("base")), None)
                if line is None:
                    print("round %d %s: NO RESULT: %s" % (r, st, (p.stdout + p.stderr)[-200:].replace("\n", " ")), flush=True)
                    if "is the game in play" in p.stdout + p.stderr or p.returncode != 0 and "base" not in p.stdout:
                        raise SystemExit("the test stopped: the game does not answer")
                    continue
                with open(os.path.join(out, "passes.txt"), "a", encoding="utf-8") as f:
                    f.write("round %d %s %s\n" % (r, st, line[10:]))
            print("round %d done" % r, flush=True)
    finally:
        if os.path.exists(SWITCH):
            os.remove(SWITCH)
