"""eyeshot.py: ask the running mod for a picture of both eyes (eyeshot.cpp, b105) and say in numbers whether the
right eye is the colour mess of SH2-045.

    python eyeshot.py                 one picture, one line of numbers
    python eyeshot.py --jpg OUT.jpg   also a small JPG to look at
    python eyeshot.py --cvar NAME VALUE [--wait S]   set a console variable first (the connector, port 8899), wait, then the picture
    python eyeshot.py --gain 2.0      brightness multiplier for the saved picture

The line: each eye's mean red/green/blue of 255 and the share of its pixels that are "loud" (very bright or very
coloured). A clean dark scene reads a few percent; the mess reads most of the eye. Verdict: MESS when one eye's loud
share is over 30 % and at least three times the other's, with the eye named; UNEVEN when one half is over 2.5 times as
bright as the other. BOTH halves are judged since 2026-12-25 (F-604: the left half was a work picture of the game, all
coloured blocks, and this said "clean"): anything but clean is photographed again, up to three times, and only what every
picture shows is called a fault of the eye; a half that is wrong in one picture and right in the next was the tool's own."""
import json, os, sys, time, urllib.request, urllib.parse

PROFILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
ASK, BMP = os.path.join(PROFILE, "sh2vr_eyeshot.txt"), os.path.join(PROFILE, "sh2vr_eyeshot.bmp")
PORT = 8899


def cvar(name, value):
    req = urllib.request.Request("http://127.0.0.1:%d/api/console/cvar" % PORT, method="POST",
                                 data=json.dumps({"name": name, "value": str(value)}).encode(), headers={"Content-Type": "application/json"})
    try:
        return urllib.request.urlopen(req, timeout=5).read().decode()[:120]
    except Exception as e:
        return "failed: %s" % e


def take(gain=1.0, timeout=8.0):
    before = os.path.getmtime(BMP) if os.path.exists(BMP) else 0
    with open(ASK, "w") as f:
        f.write("%g\n" % gain)
    t = time.time()
    while time.time() - t < timeout:
        if os.path.exists(BMP) and os.path.getmtime(BMP) > before:
            time.sleep(0.2)
            return True
        time.sleep(0.2)
    return False


def numbers(path=BMP):
    from PIL import Image
    im = Image.open(path).convert("RGB")
    w, h = im.size
    out = []
    for eye, box in (("left", (0, 0, w // 2, h)), ("right", (w // 2, 0, w, h))):
        e = im.crop(box).resize((160, 170))
        px = list(e.getdata())
        n = len(px)
        loud = sum(1 for r, g, b in px if max(r, g, b) > 150 or (max(r, g, b) - min(r, g, b)) > 70) / n
        out.append((eye, sum(p[0] for p in px) / n, sum(p[1] for p in px) / n, sum(p[2] for p in px) / n, loud))
    return out


def small_right(path=BMP):
    """the right eye as a small grey picture: for comparing two moments of the same view (the faint second picture
    of SH2-045 is not loud, so the colour count misses it; a difference against the in-play picture does not)"""
    from PIL import Image
    im = Image.open(path).convert("L")
    w, h = im.size
    return list(im.crop((w // 2, 0, w, h)).resize((178, 190)).getdata())


def differ(a, b):
    """mean absolute difference of two small_right() pictures, of 255, and the share of pixels differing by over 6"""
    n = len(a)
    return sum(abs(x - y) for x, y in zip(a, b)) / n, sum(1 for x, y in zip(a, b) if abs(x - y) > 6) / n


def verdict(nums):
    """"MESS" = the right eye (SH2-045, what the older scripts ask for); "MESS LEFT" = the left half"""
    l, r = nums[0][4], nums[1][4]
    if r > 0.30 and r > 3 * max(l, 0.01):
        return "MESS"
    if l > 0.30 and l > 3 * max(r, 0.01):
        return "MESS LEFT"
    a, b = sum(nums[0][1:4]) / 3, sum(nums[1][1:4]) / 3
    if max(a, b) > 6 and max(a, b) > 2.5 * max(min(a, b), 1.0):
        return "UNEVEN"
    return "clean" if max(l, r) < 0.10 else "unclear"


def judged(gain=1.0, tries=3, wait=1.0):
    """(verdict, numbers, what each picture said): taken again while it is not clean; None when no picture came.
    The same fault in every picture = the eye's; differing = the tool's own, and the last picture stands"""
    said, nums = [], None
    for i in range(tries):
        if i:
            time.sleep(wait)
        if not take(gain):
            break
        nums = numbers()
        said.append(verdict(nums))
        if said[-1] == "clean":
            break
    if not said:
        return None
    if len(said) > 1 and len(set(said)) > 1:
        return (said[-1] if said[-1] == "clean" else "NOT THE SAME TWICE"), nums, said
    return said[-1], nums, said


if __name__ == "__main__":
    a = sys.argv[1:]
    if "--help" in a or "-h" in a:
        print(__doc__); sys.exit(0)
    gain = float(a[a.index("--gain") + 1]) if "--gain" in a else 1.0
    if "--cvar" in a:
        i = a.index("--cvar")
        print("cvar %s = %s: %s" % (a[i + 1], a[i + 2], cvar(a[i + 1], a[i + 2])))
        time.sleep(float(a[a.index("--wait") + 1]) if "--wait" in a else 3.0)
    got = judged(gain)
    if got is None:
        print("no picture came (is the game in play, b105 or later installed?)"); sys.exit(1)
    word, nums, said = got
    print("%s%s | " % (word, " (pictures: %s)" % ", ".join(said) if len(said) > 1 else "") + " | ".join("%s eye: red %.0f green %.0f blue %.0f, loud %.0f %%" % (e, r, g, b, loud * 100) for e, r, g, b, loud in nums))
    if "--jpg" in a:
        from PIL import Image
        im = Image.open(BMP); im.thumbnail((1100, 600)); im.save(a[a.index("--jpg") + 1], quality=75)
