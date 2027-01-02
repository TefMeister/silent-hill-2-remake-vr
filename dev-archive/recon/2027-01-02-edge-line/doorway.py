"""doorway.py <out dir> look <yaw> | <out dir> <x> <y> <w> <h> <yaw> <test> [<test> ...] : DOES A PALE PATCH BOIL IN A DARK OPENING? [ID SH2-248] 2027-01-02
Real headset on the desk, James stands where he was put (set the place first with stripeshake.py --place or K2_SetActorLocation).
`look <yaw>`: holds the view turned so its middle looks along the world yaw, saves one frame of the left eye (rows 250..1150) and ends:
the picture to find the opening's box in. Otherwise: the box x y w h (of the left eye's finished picture) is read 48 frames in a row,
twice, per test (`base` or name=value[,name=value]); a test may also be `file:<name>` = that switch file put in the profile for the
test and taken away again (`file:-<name>` = the file taken AWAY for the test and put back).
  boil   : how much a point of the box changes from frame to frame (the mean spread over the 48 frames), of 255 at gain 2
  shape  : the same after the box's own mean is taken out of every frame (a patch changing SHAPE, not the whole box pulsing)
  level  : the box's mean brightness
The view's turn file is removed at the end, every setting and file put back."""
import os, re, shutil, sys, time, threading
import numpy as np
import edgeburst as B
import eyeshot
from PIL import Image
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
LOG = os.path.join(B.P, "log.txt")
def cam_yaw():
    with open(LOG, "rb") as f:
        f.seek(0, 2); f.seek(max(0, f.tell() - 200000)); t = f.read().decode("utf-8", "replace")
    m = re.findall(r"place: James at [-\d. ]+; camera at [-\d. ]+, yaw (-?\d+)", t); return float(m[-1])
if os.path.exists(B.TURN): sys.exit("sh2vr_turn.txt is already there: stopped")
look = sys.argv[2] == "look"
yaw = float(sys.argv[3] if look else sys.argv[6])
mid = (yaw - cam_yaw() + 180) % 360 - 180
open(B.TURN, "w").write("%.1f 0 0 0\n" % (mid if abs(mid) > 0.05 else 0.1))
try:
    time.sleep(3.0)
    if look:
        B.X, B.Y, B.W, B.H = 0, 250, 1400, 900; B.GAIN = "2"
        f = B.burst(4); Image.fromarray(np.clip(f[2], 0, 255).astype(np.uint8)).save(os.path.join(out, "look-%d.png" % yaw)); print("saved look-%d.png; the view's middle turned by %+.0f" % (yaw, mid)); sys.exit(0)
    B.X, B.Y, B.W, B.H = (int(v) for v in sys.argv[2:6]); B.GAIN = "2"
    for t in sys.argv[7:]:
        sets, moved = [], []
        for part in ([] if t == "base" else t.split(",")):
            if part.startswith("file:"):
                n = part[5:]; away = n.startswith("-"); n = n.lstrip("-"); text = ""
                if ":" in n: n, text = n.split(":", 1); text = text.replace("_", " ")      # file:<name>:<text with _ for spaces>
                p = os.path.join(B.P, n); off = p + ".doorway-off"
                if away and os.path.exists(p): shutil.move(p, off); moved.append((off, p))
                elif not away and not os.path.exists(p): open(p, "w").write(text); moved.append((None, p))
            else: sets.append(part.split("=", 1))
        was = {n: B.get("console/cvar?name=" + n).get("float") for n, _ in sets}
        holding = [True]
        def holder():
            while holding[0]:
                for n, v in sets: eyeshot.cvar(n, v)
                time.sleep(0.25)
        if sets: threading.Thread(target=holder, daemon=True).start()
        time.sleep(6.0 if moved else 4.0); rows = []
        for k in range(2):
            f = B.burst(48).astype(np.float32)
            boil = float(f.std(0).mean()); g = f - f.mean((1, 2), keepdims=True); rows.append((boil, float(g.std(0).mean()), float(f.mean()))); time.sleep(0.5)
        Image.fromarray(np.clip(np.hstack([f[10], f[11], f[12], f[13]]), 0, 255).astype(np.uint8)).save(os.path.join(out, "box-%s.png" % re.sub(r"[^A-Za-z0-9_+.-]", "_", t)[:80]))
        holding[0] = False; time.sleep(0.4)
        for n in was: eyeshot.cvar(n, was[n])
        for off, p in moved:
            if off: shutil.move(off, p)
            else: os.remove(p)
        r = np.mean(rows, 0)
        print("DOOR %-70s boil %.3f  shape %.3f  level %.1f   (the two: shape %.3f %.3f)" % (t, r[0], r[1], r[2], rows[0][1], rows[1][1]), flush=True)
        time.sleep(2.0 if moved else 0.5)
finally:
    if os.path.exists(B.TURN): os.remove(B.TURN)
