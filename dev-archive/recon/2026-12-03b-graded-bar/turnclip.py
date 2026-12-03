"""turnclip.py rec <name> <setting> [seconds=7]   set the 10th number, record the strip (no enemy) while someone else turns the head in jumps
   turnclip.py read <name> [...]                 per clip: the whole strip's odd share per made-up picture: median, and the six highest
   THE CAMERA CHECK for the graded bar: with the head turning, a far thing the game draws with motion (trees, bushes in
   the wind) must stay "still" for the warp exactly as under setting 3, where everything far is still by rule. If the
   camera's own motion were taken out wrongly, setting 4 would call them moving on the turn's pictures and its highest
   values would stand well above setting 3's."""
import os, subprocess, sys, time
import numpy as np
FILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "sh2vr_warpscale.txt")
X, Y, W, H = 1500, 560, 900, 280


def luma(a): return a.astype(np.float32) @ np.array([0.3, 0.6, 0.1], np.float32)


if sys.argv[1] == "rec":
    name, s = sys.argv[2], sys.argv[3]; T = sys.argv[4] if len(sys.argv) > 4 else "7"
    p = s.split(":"); open(FILE, "w").write("1.0 0 0 1 1.0 0.004 1 0 1 %s 1%s\n" % (p[0], "".join(" " + v for v in p[1:]))); time.sleep(2.3)
    f = "clips/%s.mkv" % name
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "gdigrab", "-framerate", "120", "-draw_mouse", "0", "-offset_x", str(X), "-offset_y", str(Y),
                    "-video_size", "%dx%d" % (W, H), "-t", T, "-i", "desktop", "-c:v", "libx264rgb", "-qp", "0", "-preset", "ultrafast", f], check=True)
    q = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-i", f, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE)
    frames, made, prev = [], [], None
    while True:
        b = q.stdout.read(W * H * 3)
        if len(b) < W * H * 3: break
        a = np.frombuffer(b, np.uint8).reshape(H, W, 3)
        if prev is not None and np.array_equal(a, prev): continue
        prev = a; frames.append(a.copy()); m = a[8:16, 14:36].astype(int)
        made.append(bool(m[..., 0].mean() > 200 and m[..., 2].mean() > 200 and m[..., 1].mean() < 60))
    os.remove(f); np.savez_compressed("clips/%s.npz" % name, frames=np.array(frames), made=np.array(made))
    print("%s: %d distinct pictures, %d made-up" % (name, len(frames), sum(made)))
else:
    for name in sys.argv[2:]:
        d = np.load("clips/%s.npz" % name); F = d["frames"]; made = d["made"]; v = []
        for i in range(1, len(F) - 1):
            if made[i] and not made[i - 1] and not made[i + 1]:
                a, m, b = luma(F[i - 1]), luma(F[i]), luma(F[i + 1])
                odd = np.maximum(0, np.minimum(abs(m - a), abs(m - b)) - abs(a - b) - 1.0); odd[:24, :48] = 0
                v.append((float(odd.mean()), float(abs(a - b).mean())))
        v = np.array(v); top = v[v[:, 0].argsort()[::-1][:6]]
        print("%-12s %3d runs | odd median %.3f | six highest (odd @ how much the picture really changed): %s" % (name, len(v), np.median(v[:, 0]), "  ".join("%.2f@%.0f" % (o, c) for o, c in top)))
