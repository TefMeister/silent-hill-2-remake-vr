"""rec.py <name> [seconds=1.5] [start_x start_y]: put the enemy at its start, let it walk (its own patrol), record the strip of the
   simulator window it crosses, keep the distinct frames (clips/<name>.npz: frames, made[] = the made-up-picture mark)."""
import subprocess, sys, time, numpy as np, os, ue
name = sys.argv[1]; T = float(sys.argv[2]) if len(sys.argv) > 2 else 1.5
sx, sy = (float(sys.argv[3]), float(sys.argv[4])) if len(sys.argv) > 4 else (3189.0, 46543.0)
X, Y, W, H = 1500, 560, 900, 280
os.makedirs("clips", exist_ok=True)
gs = ue.get("/api/explorer/search?query=Default__GameplayStatics&limit=1")["results"][0]["address"]
if ue.call(gs, "IsGamePaused", {"WorldContextObject": ue.pawn()}).get("result"): sys.exit("rec: the game is PAUSED (run unpause.py)")
E = open("enemy.txt").read().split()[0]
ue.setloc(E, sx, sy, 110); time.sleep(1.6)
f = "clips/%s.mkv" % name
subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "gdigrab", "-framerate", "120", "-draw_mouse", "0", "-offset_x", str(X), "-offset_y", str(Y),
                "-video_size", "%dx%d" % (W, H), "-t", str(T), "-i", "desktop", "-c:v", "libx264rgb", "-qp", "0", "-preset", "ultrafast", f], check=True)
print("enemy now at", ue.loc(E))
ue.setloc(E, sx + 3000.0, sy - 3000.0, 110)   # parked far off between clips: left alone it walks up to James and kills him
p = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-i", f, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE)
frames, made, n = [], [], 0; prev = None
while True:
    b = p.stdout.read(W * H * 3)
    if len(b) < W * H * 3: break
    a = np.frombuffer(b, np.uint8).reshape(H, W, 3); n += 1
    if prev is not None and np.array_equal(a, prev): continue
    prev = a; frames.append(a.copy())
    m = a[8:16, 14:36].astype(int)
    made.append(bool(m[..., 0].mean() > 200 and m[..., 2].mean() > 200 and m[..., 1].mean() < 60))
os.remove(f)
np.savez_compressed("clips/%s.npz" % name, frames=np.array(frames), made=np.array(made))
print("%s: %d grabbed, %d distinct, %d made-up" % (name, n, len(frames), sum(made)))
