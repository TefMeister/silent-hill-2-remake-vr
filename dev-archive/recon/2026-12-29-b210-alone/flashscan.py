"""flashscan.py <clip> [<clip> ...] [--from S] [--to S] [--crop w:h:x:y] [--gap S]     does the picture FLASH?   [ID SH2-179, SH2-183, F-762]
Reads recorded clips (no game needed, several at once). Each clip is shrunk to 32 x 18 tiles, repeated recorder frames are
dropped, then every tile is compared with its own middle value over the 9 game frames around it: a flash is a tile that
leaves that value and comes back, a walk or a fade is not. Printed: how many game frames have at least 5 % of the tiles
off by more than 12 % (and 4 of 255), the worst moments with their time in the clip, and how the whole picture's
brightness moved. Two clips of the same place and the same walk are compared by the share of flashing frames."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np

W, H, HALF = 32, 18, 4
OFF_SHARE, OFF_ABS, TILES = 0.12, 4.0, 0.05   # --abs N: another floor than 4 of 255, for a dark room


def opt(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def tiles(clip, t0, t1, crop):
    vf = ("crop=" + crop + "," if crop else "") + f"scale={W}:{H}:flags=area,format=gray16le"
    cut = (["-ss", t0] if t0 else []) + (["-to", t1] if t1 else [])
    fps = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=avg_frame_rate", "-of", "csv=p=0", clip], capture_output=True, text=True).stdout.strip().split("/")
    raw = subprocess.run(["ffmpeg", "-v", "error", "-threads", "2", *cut, "-i", clip, "-vf", vf, "-f", "rawvideo", "-"], capture_output=True).stdout
    return np.frombuffer(raw, np.uint16).reshape(-1, H, W).astype(np.float32) / 257.0, float(fps[0]) / float(fps[1] if len(fps) > 1 else 1)


def scan(clip, t0="", t1="", crop=""):
    a, fps = tiles(clip, t0, t1, crop)
    at = np.arange(len(a)) / fps + float(t0 or 0)
    new = np.r_[True, np.abs(np.diff(a, axis=0)).mean((1, 2)) > 0.02]
    a, at = a[new], at[new]
    if len(a) < 3 * HALF: return clip, None
    pad = np.pad(a, ((HALF, HALF), (0, 0), (0, 0)), mode="edge")
    mid = np.median(np.stack([pad[k:k + len(a)] for k in range(2 * HALF + 1)]), axis=0)
    dev = a - mid
    bad = ((np.abs(dev) > OFF_SHARE * np.maximum(mid, 1.0)) & (np.abs(dev) > OFF_ABS)).mean((1, 2))
    up = ((dev > OFF_SHARE * np.maximum(mid, 1.0)) & (dev > OFF_ABS)).mean((1, 2))
    whole = a.mean((1, 2)); wmid = mid.mean((1, 2))
    return clip, dict(n=len(a), fps=len(a) / max(1e-6, at[-1] - at[0]), at=at, bad=bad, up=up, whole=whole, wdev=(whole - wmid) / np.maximum(wmid, 1.0), most=np.abs(dev).max((1, 2)))


if __name__ == "__main__":
    OFF_ABS = float(opt("--abs", OFF_ABS))
    skip = {i + 1 for i, a in enumerate(sys.argv) if a.startswith("--")}
    clips = [a for i, a in enumerate(sys.argv) if i and not a.startswith("--") and i not in skip]
    with ThreadPoolExecutor(3) as ex:
        for clip, r in ex.map(lambda c: scan(c, opt("--from", ""), opt("--to", ""), opt("--crop", "")), clips):
            print(os.path.basename(clip))
            if r is None: print("   too few frames"); continue
            hit = r["bad"] >= TILES
            print("   %d game frames (%.0f a second), whole picture %.1f to %.1f of 255; FLASHING FRAMES %d = %.2f %% (brighter: %d); the whole picture off by more than 3 %%: %d" % (
                r["n"], r["fps"], r["whole"].min(), r["whole"].max(), hit.sum(), 100 * hit.mean(), (r["up"] >= TILES).sum(), (np.abs(r["wdev"]) > 0.03).sum()))
            print("      the largest step of any one tile: %.1f of 255 (99.9 %% of the frames under %.1f)" % (r["most"].max(), np.percentile(r["most"], 99.9)))
            for i in np.argsort(r["bad"])[::-1][:5]:
                print("      at %6.2f s: %4.1f %% of the picture off, whole picture %+.1f %%" % (r["at"][i], 100 * r["bad"][i], 100 * r["wdev"][i]))
