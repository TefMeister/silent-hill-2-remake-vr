"""steel_and_wood - makes our own steel and wood pictures (own noise, nothing from a game) and puts them on the
stand-in tommy gun of a test run. SH2-107, 2026-12-25.

    python steel_and_wood.py make <folder>      the six plain pictures (colour, bumps, roughness for both)
    python steel_and_wood.py wear <profile>     packs them with tools/gunpicture.py into the profile's sh2vr_newgun_tommy
                                                folder and writes the parts file beside it: wood on grip, stock and
                                                front grip, steel on the rest (test runs only; testgun.sh out takes
                                                the test gun away)
"""
import os
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PACK = os.path.join(HERE, "..", "..", "tools", "gunpicture.py")
PARTS = "sh2vr_newgun_tommy_parts.txt"
FOLDER = "sh2vr_newgun_tommy"
SIZE = 512
WOODEN = ("grip.obj", "stock.obj", "foregrip")


def noise(rng, along, across):
    """smooth noise that wraps at the edges; a bigger number = stretched further that way"""
    f = np.fft.fft2(rng.standard_normal((SIZE, SIZE)))
    y, x = np.meshgrid(np.fft.fftfreq(SIZE) * SIZE, np.fft.fftfreq(SIZE) * SIZE, indexing="ij")
    b = np.real(np.fft.ifft2(f * np.exp(-((x * along / SIZE) ** 2 + (y * across / SIZE) ** 2) * 8)))
    return (b - b.mean()) / b.std()


def bumps(height, strength):
    gx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    gy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * strength
    n = np.dstack([-gx, -gy, np.ones_like(height)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    return ((n / 2 + .5) * 255).round().astype(np.uint8)


def save(folder, name, a):
    Image.fromarray(a if a.dtype == np.uint8 else (np.clip(a, 0, 1) * 255).astype(np.uint8)).save(os.path.join(folder, name))


def make(folder):
    os.makedirs(folder, exist_ok=True)
    rng = np.random.default_rng(3)
    grain = noise(rng, 60, 1.6) * .6 + noise(rng, 25, .6) * .4
    k = np.clip(grain * .18 + .5, 0, 1)[..., None]
    save(folder, "wood.png", np.array([.19, .095, .04]) * (1 - k) + np.array([.46, .25, .11]) * k)
    save(folder, "wood-n.png", bumps(grain, .12))
    save(folder, "wood-r.png", .55 - grain * .08)
    brushed, wear = noise(rng, 40, .8), noise(rng, 6, 6)
    save(folder, "steel.png", np.array([.20, .205, .22]) * (1 + .05 * brushed[..., None]))
    save(folder, "steel-n.png", bumps(brushed, .03))
    save(folder, "steel-r.png", np.clip(.36 + .05 * brushed + .05 * wear, .1, 1))


def pack(*args):
    subprocess.run([sys.executable, PACK, *args], check=True)


def wear(profile):
    to = os.path.join(profile, FOLDER)
    if not os.path.isdir(to):
        sys.exit("the test gun is not in (testgun.sh in first)")
    with tempfile.TemporaryDirectory() as d:
        make(d)
        for what, metal in (("wood", "0"), ("steel", "1")):
            pack("colour", f"{d}/{what}.png", f"{to}/{what}-c.png", "--metal", metal)
            pack("bumps", f"{d}/{what}-n.png", f"{to}/{what}-b.png", "--rough", f"{d}/{what}-r.png")
    out = []
    with open(os.path.join(HERE, "test-gun", PARTS), encoding="utf-8") as f:
        lines = f.read().split("\n")
    for line in lines:
        if line.startswith(("picture ", "bumps ")):
            continue
        if line.startswith("mesh"):
            what = "wood" if any(w in line for w in WOODEN) else "steel"
            out += [f"picture {FOLDER}/{what}-c.png", f"bumps {FOLDER}/{what}-b.png"]
        out.append(line)
    with open(os.path.join(profile, PARTS), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))
    print("the stand-in tommy gun wears wood and steel; `tommy destroy` then a draw shows it")


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in ("make", "wear"):
        sys.exit(__doc__)
    (make if sys.argv[1] == "make" else wear)(sys.argv[2])
