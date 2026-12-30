"""shimrun.py <out folder> <rounds> [name:setting=value,...]...: light that sticks to the wall after coming through a door (Tefa's pictures, 2026-12-31 00:11). [ID SH2-082]
James is led along the way Tefa ran (x -8120 y 29890 -> x -8658 y 29998, the corridor wall ahead) at 2.5 m/s, stops, and 48 finished pictures of the left eye are taken from the stop on; 5 s later the
settled picture. The view does not move after the stop, so every patch (24 points) can be held against its own settled light. Printed: how many patches are off by more than 6 % after 1, 6, 12, 24, 47 pictures,
too BRIGHT and too dark, and how far the worst 1 % are off. <name>.jpg: the settled picture, and what was too bright (red) or too dark (blue) in picture 6 and 24.
Never in a person's own game: it moves James."""
import os, sys, threading, time
os.environ["FRAMES"] = "48"; os.environ.setdefault("GAIN", "8"); sys.dont_write_bytecode = True
import numpy as np, cv2
from PIL import Image
import shimplace as sp, shimread as r
os.environ["FRAMES"] = "48"   # shimplace.py asks for 36 when it is loaded
A, B, Z, YAW, SPEED, AT = (-8120.0, 29890.0), (-8658.0, 29998.0), 102.0, 150, 250.0, (1, 6, 12, 24, 47)


def off(pics, end):
    """per picture and patch: percent above (+) or below (-) the settled light; patches too dark or blown out are left out (nan)"""
    m, e = r.patches(pics.astype(np.float32)), r.patches(end.astype(np.float32)).mean(0); return np.where((e > 14) & (e < 235), 100 * (m - e) / np.maximum(e, 1), np.nan), e


def line(d): return " | ".join("%2d: bright %4.1f %% dark %4.1f %% worst %3.0f %%" % (t, 100 * (d[t] > 6).sum() / max(1, np.isfinite(d[t]).sum()), 100 * (d[t] < -6).sum() / max(1, np.isfinite(d[t]).sum()), np.nanpercentile(np.abs(d[t]), 99)) for t in AT)


def picture(end, d, f):
    g = np.clip(end[-1].astype(np.float32) * 1.3, 0, 255); h, w = d.shape[1] * r.B, d.shape[2] * r.B; g = g[:h, :w]; out = [np.dstack([g] * 3)]
    for t in (6, 24):
        v = cv2.resize(np.nan_to_num(d[t]).astype(np.float32), (w, h), interpolation=cv2.INTER_NEAREST); a = np.clip(np.abs(v) / 25, 0, 1)[..., None]; out.append(np.dstack([g] * 3) * (1 - a) + a * np.where(v[..., None] > 0, (255, 40, 0), (0, 80, 255)))
    Image.fromarray(cv2.resize(np.hstack(out).astype(np.uint8), (2100, 700), interpolation=cv2.INTER_AREA)).save(f, quality=88)


if __name__ == "__main__":
    import shimburst as s, ue
    out, rounds = sys.argv[1], int(sys.argv[2]); os.makedirs(out, exist_ok=True); sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[3:]] or [("base", {})]
    wrong = {c: s.now_is(c) for c, v in sp.FRESH.items() if not sp.same(s.now_is(c), v)}
    if wrong: raise SystemExit("not as after a start: %s" % wrong)
    base = {c: s.now_is(c) for c in sorted({c for _, d in sets for c in d})}; print("now:", {c.split("Gather.")[-1]: v for c, v in base.items()}, flush=True)
    if None in base.values(): raise SystemExit("a setting is not known: nothing done")
    keep = open(s.CV, "rb").read(); p = ue.pawn(); put = lambda d: open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (c, d.get(c, "%g" % v)) for c, v in base.items()).encode())
    def run():
        t0, way = time.time(), float(np.hypot(B[0] - A[0], B[1] - A[1])) / SPEED
        while time.time() - t0 < way: k = (time.time() - t0) / way; ue.setloc(p, A[0] + k * (B[0] - A[0]), A[1] + k * (B[1] - A[1]), Z)
        ue.setloc(p, B[0], B[1], Z)
    try:
        open(s.OFF, "w").write("shimrun\n"); open(s.TURN, "w").write("0 0\n"); ue.setloc(p, A[0], A[1], Z); ue.call(p, "SetActorHiddenInGame", {"bNewHidden": True}); time.sleep(2.5); turn = (YAW - (sp.cam_yaw(s.LOG) or 0) + 180) % 360 - 180; open(s.TURN, "w").write("%d 0\n" % turn)
        for rd in range(1, rounds + 1):
            for tag, d in sets:
                put(d); ue.setloc(p, A[0], A[1], Z); time.sleep(3.5); run(); a = s.burst().copy(); time.sleep(4.0); e = s.burst()[-8:].copy(); v, _ = off(a, e); print("%-9s %d  %s" % (tag, rd, line(v)), flush=True)
                if rd == 1: picture(e, v, os.path.join(out, tag + ".jpg"))
    finally:
        put({}); time.sleep(2.0); open(s.CV, "wb").write(keep); [os.remove(f) for f in (s.ASK, s.TURN, s.OFF) if os.path.exists(f)]; ue.call(p, "SetActorHiddenInGame", {"bNewHidden": False}); print("back to", {c.split("Gather.")[-1]: s.now_is(c) for c in base})
