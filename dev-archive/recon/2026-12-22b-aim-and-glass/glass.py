"""glass.py NAME [--cvar NAME VALUE ...] [--wait S] [--box x0 y0 x1 y1] [--noshot FILE]
Both eyes' picture of the flower shop glass (the view already aimed with lookat.py), the glass part of each eye laid
over the other, and ONE number for "how differently is the glass lit in the two eyes".

The box is in the LEFT eye's pixels (the eye picture is half size, both eyes side by side). The right eye's part is
found by sliding the box sideways until its sharp detail (the poster, the frame) fits best; then both are blurred
(the ghost is a broad dark beam, the detail is not the question) and compared:
    beam = mean absolute difference of the blurred parts, of 255, after taking out the eyes' overall brightness gap.
Writes NAME.png (left | right | which eye is brighter: red = left, green = right, x4).
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import eyeshot
from PIL import Image, ImageFilter, ImageChops, ImageStat

BOX = (318, 70, 575, 560)


def measure(path, name, box=BOX, write=True):
    im = Image.open(path).convert("L")
    w, h = im.size
    half = w // 2
    left, right = im.crop((0, 0, half, h)), im.crop((half, 0, w, h))
    a = left.crop(box)
    edges_a = a.filter(ImageFilter.FIND_EDGES)
    best = None
    for dx in range(-120, 121, 2):
        b = (box[0] + dx, box[1], box[2] + dx, box[3])
        if b[0] < 0 or b[2] > half: continue
        e = right.crop(b).filter(ImageFilter.FIND_EDGES)
        score = ImageStat.Stat(ImageChops.difference(edges_a, e)).mean[0]
        if best is None or score < best[0]: best = (score, dx)
    dx = best[1]
    b = right.crop((box[0] + dx, box[1], box[2] + dx, box[3]))
    ba, bb = a.filter(ImageFilter.GaussianBlur(9)), b.filter(ImageFilter.GaussianBlur(9))
    ma, mb = ImageStat.Stat(ba).mean[0], ImageStat.Stat(bb).mean[0]
    pa, pb = list(ba.getdata()), list(bb.getdata())
    gap = mb - ma
    beam = sum(abs((y - gap) - x) for x, y in zip(pa, pb)) / len(pa)
    if write:
        cw, ch = a.size
        out = Image.new("RGB", (cw * 3 + 8, ch))
        out.paste(a.convert("RGB"), (0, 0)); out.paste(b.convert("RGB"), (cw + 4, 0))
        which = Image.new("RGB", (cw, ch))
        which.putdata([(min(255, max(0, int((x - (y - gap)) * 4))), min(255, max(0, int(((y - gap) - x) * 4))), 0) for x, y in zip(pa, pb)])
        out.paste(which, (cw * 2 + 8, 0))
        out.save(os.path.join(HERE, name + ".png"))
    return beam, dx, ma, mb


if __name__ == "__main__":
    a = sys.argv[1:]
    name = a[0]
    wait = float(a[a.index("--wait") + 1]) if "--wait" in a else 4.0
    box = tuple(int(v) for v in a[a.index("--box") + 1:a.index("--box") + 5]) if "--box" in a else BOX
    i = 0
    did = False
    while i < len(a):
        if a[i] == "--cvar":
            print("cvar %s = %s: %s" % (a[i + 1], a[i + 2], eyeshot.cvar(a[i + 1], a[i + 2])[:80])); did = True; i += 3
        else: i += 1
    if did: time.sleep(wait)
    if "--noshot" in a:
        path = a[a.index("--noshot") + 1]
    else:
        if not eyeshot.take(1.0): print("no picture came"); sys.exit(1)
        path = os.path.join(HERE, name + "-eyes.png"); Image.open(eyeshot.BMP).save(path)
    beam, dx, ma, mb = measure(path, name, box)
    print("%s: beam %.2f of 255 (the right eye's part found %d px sideways; glass brightness left %.1f, right %.1f)" % (name, beam, dx, ma, mb), flush=True)
