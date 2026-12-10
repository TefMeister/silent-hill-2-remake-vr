"""walk.py [steps] [stick x] [stick y] [seconds a step]: James walks in steps with the decal hide module ON. At every
step: a picture with it on, then count-only (everything drawn), then count-only again (the noise between two pictures
of the same thing), compared in 16 x 16 blocks; and the module's own tally of the stretch: taken out, put back, LATE.
A decal that is out while it could be seen shows as blocks that differ more than the noise does."""
import os, re, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-10d-less-to-draw")); sys.path.insert(0, os.path.join(H, "..", "2026-12-09d-b065-load-screen"))
import measure as m, pressrun as p
from PIL import Image, ImageChops
ue = p.ue
steps = int(sys.argv[1]) if len(sys.argv) > 1 else 8
sx = float(sys.argv[2]) if len(sys.argv) > 2 else 0.0; sy = float(sys.argv[3]) if len(sys.argv) > 3 else 1.0
secs = float(sys.argv[4]) if len(sys.argv) > 4 else 0.7
tag = sys.argv[5] if len(sys.argv) > 5 else "walk"
F = os.path.join(m.PROFILE, "sh2vr_decalhide.txt"); old = open(F).read() if os.path.exists(F) else None
def mode(t, wait): open(F, "w").write(t + "\n"); time.sleep(wait)
def shot(name):
    f = os.path.join(H, name + ".png"); p.vb_sim.screenshot(f); return Image.open(f).convert("L")
def blocks(a, b):
    d = ImageChops.difference(a, b); w, h = d.size
    small = d.resize((w // 16, h // 16), Image.BOX)      # each pixel = the mean difference of one 16 x 16 block
    px = list(small.getdata()); return max(px), sum(1 for v in px if v >= 6), px, small.size
def tally(text):
    t = [0, 0, 0, 0, 0, 0]; outs = []
    for r in re.findall(r"OUT now (\d+) \| since the last line: taken out (\d+), put back (\d+) \(left the middle of the view or came near (\d+), a neighbour was drawn first (\d+), LATE its own surface was already drawn (\d+), other (\d+)\)", text):
        outs.append(int(r[0]))
        for k in range(6): t[k] += int(r[k + 1])
    return outs, t
try:
    mode("1", 6.0); m.clear_box()
    for i in range(steps + 1):
        pos = os.path.getsize(m.LOG)
        if i > 0:
            ue.post("/api/input/gamepad", {"leftStick": {"x": sx, "y": sy}, "duration": secs}); time.sleep(secs + 1.6)
        m.clear_box()
        on = shot("%s-%02d-on" % (tag, i))
        text = m.read_from(pos); m.check(text); outs, t = tally(text)
        mode("0", 2.6); off1 = shot("%s-%02d-off" % (tag, i)); time.sleep(0.4); off2 = shot("%s-%02d-off2" % (tag, i))
        mode("1", 2.2)
        mx, n, px, size = blocks(on, off1); nmx, nn, npx, _ = blocks(off1, off2)
        worse = [k for k in range(len(px)) if px[k] >= 6 and px[k] > 2 * npx[k] + 4]
        where = sorted(set((k % size[0] * 16, k // size[0] * 16) for k in worse))[:6]
        x, y, z = ue.loc(ue.pawn())
        print("step %2d  James (%.0f, %.0f)  out %s  walking: taken out %d, put back %d (left view/near %d, neighbour first %d, LATE %d, other %d) | on vs off: worst block %d, %d blocks differ; off vs off (noise): worst %d, %d blocks; beyond the noise: %d %s"
              % (i, x, y, outs[-1] if outs else "?", t[0], t[1], t[2], t[3], t[4], t[5], mx, n, nmx, nn, len(worse), where if worse else ""), flush=True)
except m.Hurt as e: print("STOP:", e)
finally:
    if old is None:
        if os.path.exists(F): os.remove(F)
    else: open(F, "w").write(old)
