"""shimtest.py <out folder> <pictures> <name:setting=value,...> ... : how much does each point of the FINISHED picture (after DLSS, the
left eye, what the headset gets) change from picture to picture with James and the headset standing still, under each set of values? [ID SH2-082]
"base" with nothing after the colon = nothing changed. The finished picture has one size whatever the inner size, so the sets compare point by point.

Per set: FINE = the spread of detail of a few pixels, PATCH = the spread of soft 16-pixel patches (changing light), both in shades of 255;
mean and the worst 1 % of the picture, after every picture was lined up with the others (the headset on the desk trembles). A map of the fine flicker is saved per set (<name>-flicker.png) and one picture.
sh2vr_notune.txt keeps tuning.cpp from putting its own values back; the values go in through sh2vr_devcvars.txt (the last line of a name
counts since b217). At the end both files are as they were. BOXES="name:x0,y0,x1,y1;..." (pixels of the finished picture) adds single spots."""
import json, os, re, sys, time, urllib.request, warnings
warnings.simplefilter("ignore")
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import eyeshot
import cv2
import numpy as np
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
Image.MAX_IMAGE_PIXELS = None
CV, OFF, LOG = (os.path.join(eyeshot.PROFILE, f) for f in ("sh2vr_devcvars.txt", "sh2vr_notune.txt", "log.txt"))
SETTLE = float(os.environ.get("SETTLE", 3.0))
BOX = {b.split(":")[0]: tuple(int(v) for v in b.split(":")[1].split(",")) for b in os.environ.get("BOXES", "").split(";") if b}


def now_is(name):
    try: return json.load(urllib.request.urlopen("http://127.0.0.1:8899/api/console/cvar?name=" + name, timeout=5)).get("float")
    except Exception: return None


def finished(timeout=8.0):
    """one finished picture, grey, or None"""
    before = os.path.getmtime(eyeshot.BMP) if os.path.exists(eyeshot.BMP) else 0
    open(eyeshot.ASK, "w").write(os.environ.get("GAIN", "4.0") + " out\n"); t = time.time()
    while time.time() - t < timeout:
        if os.path.exists(eyeshot.BMP) and os.path.getmtime(eyeshot.BMP) > before:
            time.sleep(0.15)
            try: im = Image.open(eyeshot.BMP).convert("RGB"); im.load(); return im
            except Exception: pass
        time.sleep(0.03)
    return None


EYE = 2112   # the finished picture's left eye is whole and full size in the first 2112 columns at EVERY inner size; what lies right of it is not an eye


def soft(a, b=9): return cv2.GaussianBlur(a, (0, 0), b / 3.0)


def lined_up(a, ref):
    """picture a moved by less than a pixel or so onto ref (shift, turn and slant together: the headset on the desk trembles), and how far it had moved"""
    s = 0.5; A, R = (cv2.resize(cv2.GaussianBlur(x, (0, 0), 1.2), None, fx=s, fy=s, interpolation=cv2.INTER_AREA) for x in (a, ref)); H = np.eye(3, dtype=np.float32)
    try: _, H = cv2.findTransformECC(R, A, H, cv2.MOTION_HOMOGRAPHY, (cv2.TERM_CRITERIA_EPS | cv2.TERM_CRITERIA_COUNT, 60, 1e-7), None, 5)
    except cv2.error: return a, float("nan")
    S = np.diag([s, s, 1.0]); H = np.linalg.inv(S) @ H @ S; c = H @ np.array([a.shape[1] / 2, a.shape[0] / 2, 1.0]); c = c[:2] / c[2]
    return cv2.warpPerspective(a, H, (a.shape[1], a.shape[0]), flags=cv2.INTER_LANCZOS4 | cv2.WARP_INVERSE_MAP, borderMode=cv2.BORDER_REPLICATE), float(np.hypot(c[0] - a.shape[1] / 2, c[1] - a.shape[0] / 2))


def place(): return (re.findall(r"camera at ([-\d]+ [-\d]+ [-\d]+), yaw ([-\d]+) pitch ([-\d]+)", open(LOG, "rb").read()[-60000:].decode("utf-8", "replace")) or [None])[-1]


def measure(n):
    """n pictures one after the other, then each lined up with the middle one; the spread of what is left"""
    pics = []
    while len(pics) < n:
        im = finished()
        if im is None: raise SystemExit("no picture came: is the game in play?")
        im = im.crop((0, 0, EYE, im.size[1])); pics.append(np.asarray(im.convert("L"), np.float32))
    ref = pics[n // 2]
    with ThreadPoolExecutor(4) as ex: got = list(ex.map(lambda p: lined_up(p, ref), pics))
    al = np.stack([g[0] for g in got])[:, 16:-16, 16:-16]; m = np.stack([soft(p) for p in al]); raw = np.stack([p - soft(p) for p in pics])[:, 16:-16, 16:-16]
    return im, (al - m).std(0), m.std(0), m.mean(0), raw.std(0), max(g[1] for g in got)


if __name__ == "__main__":
    out, n = sys.argv[1], int(sys.argv[2]); os.makedirs(out, exist_ok=True)
    sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[3:]]
    keep = open(CV, "rb").read(); touched = sorted({k for _, d in sets for k in d}); base = {k: now_is(k) for k in touched}
    print("before:", base); assert all(v is not None for v in base.values()) and not os.path.exists(OFF)
    def put(d): open(CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (k, d.get(k, "%g" % base[k])) for k in touched).encode())
    try:
        open(OFF, "w").write("shimtest\n"); time.sleep(0.5); at = place(); seen = {}
        for name, d in sets:
            put(d); time.sleep(SETTLE); got = {k.split(".")[-1]: now_is(k) for k in touched}
            last, fine, patch, light, raw, moved = measure(n)
            tag = name if name not in seen else name + str(seen[name] + 1); seen[name] = seen.get(name, 0) + 1
            last.save(os.path.join(out, tag + ".jpg"), quality=92)
            big = fine[:fine.shape[0] // 4 * 4, :fine.shape[1] // 4 * 4].reshape(fine.shape[0] // 4, 4, -1, 4).max((1, 3))
            Image.fromarray(np.clip(big * 12, 0, 255).astype(np.uint8)).save(os.path.join(out, tag + "-flicker.png"))
            print(time.strftime("%H:%M:%S"), "%-9s FINE %.3f, worst 1%% %.2f (not lined up %.3f, %.2f; moved %.2f px) PATCH %.3f, worst 1%% %.2f, light %.0f" % (
                tag, fine.mean(), np.percentile(fine, 99), raw.mean(), np.percentile(raw, 99), moved, patch.mean(), np.percentile(patch, 99), light.mean()),
                "; ".join("%s %.2f" % (b, fine[y0:y1, x0:x1].mean()) for b, (x0, y0, x1, y1) in BOX.items()), got, "" if place() == at else "THE VIEW MOVED", flush=True)
    finally:
        put({}); time.sleep(2.5); print("after:", {k: now_is(k) for k in touched})
        open(CV, "wb").write(keep); os.path.exists(OFF) and os.remove(OFF)
