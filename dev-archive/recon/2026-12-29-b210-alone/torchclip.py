"""torchclip.py <clip> [--crop w:h:x:y] : the flashlight switched on and off in a recording: does the lit wall ever get BRIGHTER than its steady lit
level, right around a switch? [ID SH2-183, F-761]
Every frame of the clip, 32 x 18 tiles of brightness. The tiles that follow the lamp are found by themselves (bright when on, dark when off).
A switch = their mean crossing half way. Around each: the steady level on the lit side (0.5 to 1.5 s away) against the highest single frame
within 0.5 s. FLASH = more than 8 % over the steady lit level. torchclip.py --selftest makes two clips (one with a planted flash) and checks itself."""
import os, subprocess, sys, tempfile
import numpy as np
W, H = 32, 18


def tiles(clip, crop=None):
    vf = ("crop=%s," % crop if crop else "") + "scale=%d:%d:flags=area,format=gray" % (W, H)
    fps = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=avg_frame_rate", "-of", "csv=p=0", clip], capture_output=True, text=True).stdout.strip().strip(",")
    a, b = (fps.split("/") + ["1"])[:2]
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", clip, "-vf", vf, "-fps_mode", "passthrough", "-f", "rawvideo", "-"], capture_output=True).stdout
    return np.frombuffer(raw, np.uint8).reshape(-1, H * W).astype(float), float(a) / float(b)


def look(clip, crop=None, say=True):
    f, fps = tiles(clip, crop); lo, hi = np.percentile(f, 10, axis=0), np.percentile(f, 90, axis=0)
    lit = np.argsort(hi - lo)[-40:]; m = f[:, lit].mean(axis=1); a, b = np.percentile(m, 10), np.percentile(m, 90); mid = (a + b) / 2
    if say: print("%s: %d frames at %.0f a second; the lamp's tiles: %.1f dark, %.1f lit" % (os.path.basename(clip), len(f), fps, a, b))
    if b - a < 4: print("   the lamp's light does not show in this picture"); return None
    on = m > mid; at = [i for i in range(1, len(m)) if on[i] != on[i - 1]]; keep = []
    for i in at:
        if not keep or i - keep[-1] > 0.5 * fps: keep.append(i)
    bad = 0
    for i in keep:
        s = int(0.5 * fps); far = m[i + s:i + 3 * s] if on[min(i + 3, len(m) - 1)] else m[max(0, i - 3 * s):max(1, i - s)]
        if len(far) < 5: continue
        steady, peak = float(np.median(far)), float(m[max(0, i - s):i + s].max()); flash = peak > steady + 0.08 * (steady - a) + 1.0; bad += flash
        if say: print("   %6.2f s %s: steady lit %.1f, highest frame around it %.1f (%+.0f %%)%s" % (i / fps, "on " if on[min(i + 3, len(m) - 1)] else "off", steady, peak, 100 * (peak - steady) / max(1, steady - a), "  FLASH" if flash else ""))
    if say: print("   %d switches, %d with a flash" % (len(keep), bad))
    return len(keep), bad


if __name__ == "__main__":
    if "--selftest" in sys.argv:
        d = tempfile.mkdtemp(); ok = True
        for name, extra in (("steady", ""), ("flash", "+70*between(mod(n,240),118,119)")):
            p = os.path.join(d, name + ".mp4")
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "lavfi", "-i", "color=c=black:s=640x360:r=60:d=16", "-vf", "format=gray,geq=lum='if(between(X,200,440)*between(Y,100,260),20+60*lt(mod(N,240),120)%s,20)'" % extra.replace("n,", "N,"), "-pix_fmt", "yuv420p", p])
            r = look(p); ok &= r is not None and (r[1] == 0 if name == "steady" else r[1] >= 3)
        print("SELFTEST", "OK" if ok else "FAILED"); sys.exit(not ok)
    c = sys.argv[sys.argv.index("--crop") + 1] if "--crop" in sys.argv else None
    for p in [a for a in sys.argv[1:] if a.endswith((".mp4", ".mkv", ".avi"))]: look(p, c)
