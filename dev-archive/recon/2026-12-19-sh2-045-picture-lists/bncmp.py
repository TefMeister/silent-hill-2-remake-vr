"""per eye: how much does the picture change with the bent-normal step on / off, against the change between two pictures with nothing changed"""
import sys, time
sys.path.insert(0, sys.argv[1])
import eyeshot
from PIL import Image, ImageChops, ImageStat
BN = "r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal"
def grab(v):
    eyeshot.cvar(BN, v); time.sleep(5); eyeshot.take(); im = Image.open(eyeshot.BMP).convert("L"); im.load(); return im
def d(a, b):
    w, h = a.size; x = ImageChops.difference(a, b)
    return ["%.2f" % ImageStat.Stat(x.crop(box)).mean[0] for box in ((0, 0, w // 2, h), (w // 2, 0, w, h))]
a1 = grab(1); a2 = grab(1); b1 = grab(0); b2 = grab(0); a3 = grab(1)
print("left, right mean difference of 255")
print("on vs on  (noise):", d(a1, a2)); print("off vs off (noise):", d(b1, b2))
print("on vs off         :", d(a1, b1), d(a2, b2), d(a3, b2))
x = ImageChops.difference(a2, b2).point(lambda v: min(255, v * 12)); x.save(sys.argv[2])
