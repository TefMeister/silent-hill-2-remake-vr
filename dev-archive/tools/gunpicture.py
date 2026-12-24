"""gunpicture.py -- makes a bought model's pictures ready for our guns in Silent Hill 2 (SH2-107; src/gunpicture.h, 2026-12-24).
    python gunpicture.py colour <in> <out.png> [--max 2048]            the base colour: 8 bit, no bigger than --max on a side
    python gunpicture.py bumps  <in> <out.png> [--max 2048] [--opengl]  a normal picture. The engine reads every PNG as a colour picture
                                                                        (sRGB) and bends its numbers: they are bent the other way here, so
                                                                        they come out right. --opengl: the picture's green points up (Blender,
                                                                        most shops); the engine wants it down, so green is turned over.
    python gunpicture.py test-bumps <out.png>                          a test picture: rows of round studs, to see bumps at once
    python gunpicture.py selftest
Then in the gun's parts file, before its mesh lines:   picture <folder>/<out.png>    bumps <folder>/<out.png>
"""
import sys
import numpy as np
from PIL import Image


def to_srgb(v): return np.where(v <= 0.0031308, v * 12.92, 1.055 * np.power(np.maximum(v, 1e-9), 1 / 2.4) - 0.055)
def from_srgb(s): return np.where(s <= 0.04045, s / 12.92, np.power((s + 0.055) / 1.055, 2.4))


def load(path, most):
    im = Image.open(path).convert("RGB")
    if max(im.size) > most: k = most / max(im.size); im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    return np.asarray(im, dtype=np.float64) / 255.0


def save(a, path): Image.fromarray(np.clip(np.rint(a * 255), 0, 255).astype(np.uint8), "RGB").save(path, optimize=True); print("wrote", path.replace("\\", "/").split("/")[-1], a.shape[1], "x", a.shape[0])


def bumps(a, opengl):
    n = a * 2 - 1
    if opengl: n[..., 1] = -n[..., 1]
    n /= np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-6)     # a shrunk picture's normals are a little short
    return to_srgb((n + 1) / 2)


def studs(size=512, across=8):
    y, x = np.mgrid[0:size, 0:size] / (size / across)
    dx, dy = (x % 1 - 0.5) * 2, (y % 1 - 0.5) * 2
    r = np.sqrt(dx * dx + dy * dy); k = np.where(r < 0.7, 1.0, 0.0)     # half balls standing out: green down = the engine's way
    nx, ny = dx / 0.7 * k * 0.9, dy / 0.7 * k * 0.9
    return np.stack([nx, ny, np.sqrt(np.maximum(1 - nx * nx - ny * ny, 0.05))], axis=2) / 2 + 0.5


def selftest():
    a = np.random.default_rng(1).uniform(-1, 1, (64, 64, 3)); a[..., 2] = np.abs(a[..., 2]) + 0.2; a /= np.linalg.norm(a, axis=2, keepdims=True)
    out = from_srgb(np.rint(bumps((a + 1) / 2, False) * 255) / 255) * 2 - 1      # as the engine reads the saved file back
    off = np.degrees(np.arccos(np.clip((out * a).sum(axis=2) / np.linalg.norm(out, axis=2), -1, 1)))
    print("bumps after the engine's reading: worst %.2f degrees off, mean %.2f" % (off.max(), off.mean()))
    up = from_srgb(bumps((a + 1) / 2, True)) * 2 - 1
    ok = off.max() < 1.0 and np.abs(up[..., 1] + a[..., 1]).max() < 1e-6
    print("PASS" if ok else "FAIL"); return 0 if ok else 1


if __name__ == "__main__":
    a = [x for x in sys.argv[1:] if not x.startswith("--")]
    most = int(sys.argv[sys.argv.index("--max") + 1]) if "--max" in sys.argv else 2048
    if "--max" in sys.argv: a.remove(str(most))
    if a[:1] == ["selftest"]: sys.exit(selftest())
    if a[:1] == ["test-bumps"] and len(a) == 2: save(bumps(studs(), False), a[1])
    elif a[:1] == ["colour"] and len(a) == 3: save(load(a[1], most), a[2])
    elif a[:1] == ["bumps"] and len(a) == 3: save(bumps(load(a[1], most), "--opengl" in sys.argv), a[2])
    else: print(__doc__)
