"""wipeab.py <switch file name> <state,state,...> <rounds> [shots=8] : does a switch file change the picture, and the difference between the eyes?
[ID SH2-082, SH2-091]. For the pretend headset, where the picture burst of 2026-12-30 does not fit: only the both-eyes picture is used (eyeshot, before DLSS).

For each state in turn (e.g. sh2vr_bouncewipe.txt 0,3 or sh2vr_farshare.txt 0,1,2), <rounds> times over: the number is written into the switch file in the
profile, SETTLE seconds pass (default 8: the bounce light remembers 64 frames), <shots> pictures of both eyes are taken and averaged. Printed for each:
  eyes   = eyediff's line: how much of the picture both eyes share is lit differently
  moved  = how far this state's averaged picture is from the FIRST state's of the same round, mean and worst 1 % (levels of 255, after a blur of 2 points)
  again  = the same between two takes of the SAME state (the floor: what the scene does by itself)
Nothing in the game is moved: stand James where the look is wanted first. The switch file is left as it was found."""
import os
import sys
import time

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-30-shimmer"))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import cv2  # noqa: E402
import numpy as np  # noqa: E402
import eyediff as e  # noqa: E402
import eyeshot  # noqa: E402

SETTLE = float(os.environ.get("SETTLE", "8"))


def take(n):
    out = []
    for _ in range(n):
        if not eyeshot.take(8.0):
            raise SystemExit("no picture of both eyes came: is the game in play?")
        out.append(cv2.imread(eyeshot.BMP, 0).astype(np.float32))
    return np.mean(out, 0)


def far(a, b):
    d = np.abs(cv2.GaussianBlur(a, (0, 0), 2) - cv2.GaussianBlur(b, (0, 0), 2))
    return float(d.mean()), float(np.percentile(d, 99))


if __name__ == "__main__":
    name, states, rounds = sys.argv[1], sys.argv[2].split(","), int(sys.argv[3])
    shots = int(sys.argv[4]) if len(sys.argv) > 4 else 8
    path = os.path.join(eyeshot.PROFILE, name)
    before = open(path, "rb").read() if os.path.exists(path) else None
    try:
        for r in range(rounds):
            first = None
            for s in states:
                with open(path, "w") as f:
                    f.write(s + "\n")
                time.sleep(SETTLE)
                m = take(shots)
                m2 = take(shots)
                w = m.shape[1] // 2
                d, _ = e.compare(m[:, :w], m[:, w:])
                again = far(m, m2)
                if first is None:
                    first = m
                moved = far(m, first)
                print("round %d  %s=%s  eyes: %s | moved %.2f / %.2f | again %.2f / %.2f | mean level %.1f" % (
                    r + 1, name.replace("sh2vr_", "").replace(".txt", ""), s, e.line(d), moved[0], moved[1], again[0], again[1], float(m.mean())), flush=True)
    finally:
        if before is None:
            if os.path.exists(path):
                os.remove(path)
        else:
            open(path, "wb").write(before)
