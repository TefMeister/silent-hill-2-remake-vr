"""shimmer_eye.py TAG [N]: like shimmer.py but from the mod's own eye picture (sh2vr_eyeshot: both eyes at the game's
own render size), N pictures about 0.3 s apart with the head still. Saves TAG-eye-map.png, TAG-eye-0.png and
TAG-eye-1.png (two single frames, to compare a crop by eye)."""
import os, shutil, sys, time
import numpy as np
from PIL import Image
PROF = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
tag = sys.argv[1]; n = int(sys.argv[2]) if len(sys.argv) > 2 else 10
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "shimmer"); os.makedirs(out, exist_ok=True)
bmp = os.path.join(PROF, "sh2vr_eyeshot.bmp")
frames = []
for i in range(n):
    before = os.path.getmtime(bmp) if os.path.exists(bmp) else 0
    open(os.path.join(PROF, "sh2vr_eyeshot.txt"), "w").write("1\n")
    for _ in range(300):
        time.sleep(0.01)
        if os.path.exists(bmp) and os.path.getmtime(bmp) != before: break
    time.sleep(0.15)
    im = Image.open(bmp).convert("RGB")
    if i < 2: im.save(os.path.join(out, "%s-eye-%d.png" % (tag, i)))
    frames.append(np.asarray(im.convert("L"), dtype=np.float32))
a = np.stack(frames); sd = a.std(axis=0)
print("%s: %d pictures %dx%d, mean flicker %.2f, pixels over 6: %.1f %%, over 12: %.2f %%, mean brightness %.1f" %
      (tag, len(frames), sd.shape[1], sd.shape[0], sd.mean(), (sd > 6).mean() * 100, (sd > 12).mean() * 100, a.mean()))
Image.fromarray(np.clip(sd * 12, 0, 255).astype(np.uint8)).save(os.path.join(out, tag + "-eye-map.png"))
