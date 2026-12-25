"""gunpicture.py -- makes a bought model's pictures ready for our guns in Silent Hill 2 (SH2-107; src/gunpicture.h, 2026-12-24).
    python gunpicture.py colour <in> <out.png> [--metal <x>] [--max 2048]             the base colour, with "metal or not" in its fourth channel
    python gunpicture.py bumps  <in> <out.png> [--rough <x>] [--max 2048] [--opengl]  the normal picture, with the roughness in its fourth channel
    python gunpicture.py test-bumps <out.png>                                         a test picture: rows of round studs, to see bumps at once
    python gunpicture.py selftest
<x> = a number 0..1 for the whole part, or a grey picture, or one channel of a packed one: orm.png:g (glTF packs roughness in g, metal in b).
    metal: 1 = bare metal, 0 = paint, wood, plastic, rubber (the default). rough: 0 = a mirror, 1 = chalk (default 0.5). A GLOSS picture is
    the other way round: gloss.png:inv. The pistol's material reads them there [verified-live 2026-12-25]; a picture with NO fourth channel is
    all metal and quite dull.
The engine reads every PNG as a colour picture (sRGB) and bends the numbers of its first three channels: a normal picture is bent the other
way here, so it comes out right; the fourth is never bent. --opengl: the picture's green points up (Blender, most shops); the engine wants
it down, so green is turned over.
Then in the gun's parts file, before its mesh lines:   picture <folder>/<out.png>    bumps <folder>/<out.png>
A part needs a `picture` to wear `bumps`: with bumps alone it gets its plain colour.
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


def fourth(what, shape):
    """a number, a grey picture, or one channel of a picture (name:r / :g / :b, name:inv = turned over) as h x w numbers 0..1"""
    try: return np.full(shape, min(max(float(what), 0.0), 1.0))
    except ValueError: pass
    path, _, ch = what.rpartition(":") if what.rsplit(":", 1)[-1] in ("r", "g", "b", "inv") else (what, "", "")
    im = Image.open(path); im = im.convert("RGB").split()["rgb".index(ch)] if ch in ("r", "g", "b") else im.convert("L")
    v = np.asarray(im.resize((shape[1], shape[0]), Image.LANCZOS), dtype=np.float64) / 255.0
    return 1 - v if ch == "inv" else v


def save(a, path, alpha=None):
    out = np.clip(np.rint((a if alpha is None else np.dstack([a, alpha])) * 255), 0, 255).astype(np.uint8)
    Image.fromarray(out).save(path, optimize=True); print("wrote", path.replace("\\", "/").split("/")[-1], a.shape[1], "x", a.shape[0])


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
    import os, tempfile
    with tempfile.TemporaryDirectory() as d:
        orm, out = os.path.join(d, "orm.png"), os.path.join(d, "o.png"); Image.new("RGB", (8, 8), (10, 51, 204)).save(orm)
        for what, want in (("0.25", 64), (orm + ":g", 51), (orm + ":b", 204), (orm + ":r", 10)):
            save(np.full((16, 16, 3), 0.5), out, fourth(what, (16, 16))); got = Image.open(out)
            if got.mode != "RGBA" or got.getpixel((3, 3))[3] != want or got.getpixel((3, 3))[:3] != (128, 128, 128): ok = False; print("fourth channel wrong for", what.split(os.sep)[-1], got.mode, got.getpixel((3, 3)))
    print("PASS" if ok else "FAIL"); return 0 if ok else 1


def option(name, default):
    if name not in sys.argv: return default
    i = sys.argv.index(name); v = sys.argv[i + 1]; del sys.argv[i:i + 2]; return v


if __name__ == "__main__":
    most, metal, rough = int(option("--max", 2048)), option("--metal", "0"), option("--rough", "0.5")
    a = [x for x in sys.argv[1:] if not x.startswith("--")]
    if a[:1] == ["selftest"]: sys.exit(selftest())
    if a[:1] == ["test-bumps"] and len(a) == 2: save(bumps(studs(), False), a[1], fourth(rough, (512, 512)))
    elif a[:1] == ["colour"] and len(a) == 3: c = load(a[1], most); save(c, a[2], fourth(metal, c.shape[:2]))
    elif a[:1] == ["bumps"] and len(a) == 3: c = load(a[1], most); save(bumps(c, "--opengl" in sys.argv), a[2], fourth(rough, c.shape[:2]))
    else: print(__doc__)
