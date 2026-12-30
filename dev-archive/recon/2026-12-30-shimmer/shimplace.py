"""shimplace.py <out folder> <2|3|4> [name:setting=value,...]...: the three places Tefa named on 2026-12-30 (23:11 to 23:12), sets of settings in turn, two rounds. [ID SH2-082]
James is set where he stood and turned to the same side, the view sways by half a degree like a head does, 36 finished pictures a set, read as in
shimread.py: QUICK (a flicker), SLOW (the light wanders or fades and jumps back). JUMP = how often a patch's light rises or falls by 8 % or more in one frame, per 1000 patches a second.
James himself is hidden meanwhile: with the controllers asleep his sleeve hung over the spot that shimmers most (Tefa saw it, 2026-12-30). TURN_BY="8" looks that much further
to the right. The pictures are removed after reading (90 MB each) unless KEEP=1; <place>-<set>.jpg stays: picture and where the light wanders (white = 4 %).
Never in a person's own game: it moves James. Start with start.py (saveswap). A setting the game does not know is said and its set is left out."""
import os, sys, time
os.environ["FRAMES"] = "36"
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
import re
import numpy as np
import shimread as r
from concurrent.futures import ProcessPoolExecutor
SETTLE = float(os.environ.get("SETTLE", "2.5"))   # seconds after a change. A set that changes how BRIGHT the room is needs 8: with 64 frames of memory a quarter of the step is left after 2.5 s and reads as SLOW (2026-12-31)
PLACES = {"2": (-8066, 30840, 105, 10), "3": (-9168, 30989, 102, 114), "4": (-9236, 30476, 108, -88)}   # James, and the camera's turn in the place line
SETS = [("base", {}), ("grid16", {"r.Lumen.ScreenProbeGather.DownsampleFactor": "16"}), ("budget300", {"r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget": "300"}),
        ("ray10", {"r.Lumen.ScreenProbeGather.MaxRayIntensity": "10"}), ("jitter0", {"r.Lumen.ScreenProbeGather.FixedJitterIndex": "0"}), ("keep32", {"r.Lumen.ScreenProbeGather.Temporal.MaxFramesAccumulated": "32"})]

G = "r.Lumen.ScreenProbeGather."   # as they stand after a start of b221 (b220: ScreenTraces 1 and the two TraceMeshSDFs 0 and 1; b219: DistanceThreshold 0.005; b218: MaxFramesAccumulated 10 too), read 2026-12-30; anything else = a leftover of a test, and "base" would not be base
FRESH = {G + "DownsampleFactor": 32, G + "FixedJitterIndex": -1, G + "MaxRayIntensity": 40, G + "RadianceCache.NumProbesToTraceBudget": 0, G + "Temporal.MaxFramesAccumulated": 64, G + "TracingOctahedronResolution": 8, G + "ScreenTraces": 0, "r.Lumen.TraceMeshSDFs.Allow": 1, "r.Lumen.Reflections.TraceMeshSDFs": 0, G + "TemporalFilterProbes": 1, G + "Temporal.DistanceThreshold": 0.0015}


def same(a, b): return a is not None and abs(a - b) < 1e-5


def jumps(m, good):
    d = np.abs(np.diff(m, axis=0)) / np.maximum(0.5 * (m[1:] + m[:-1]), 1); return 1000.0 * (d[:, good] > 0.08).sum() / max(1, good.sum()) / (len(d) / 72.0 if len(d) else 1)


def read(f):
    a, ok, moved = r.lay(np.load(f)); m = r.patches(a); good = (r.patches(ok.astype(np.float32)) > 0.9) & (m.mean(0) > 12); good[:4] = good[-4:] = False; good[:, :4] = good[:, -4:] = False
    q, s = r.split(m); from PIL import Image; import cv2
    if f.endswith("-1.npy"):
        g = np.load(f, mmap_mode="r")[18][:s.shape[0] * r.B, :s.shape[1] * r.B]; b = cv2.resize(np.where(good, np.clip(s / 4, 0, 1), 0).astype(np.float32) * 255, (g.shape[1], g.shape[0]), interpolation=cv2.INTER_NEAREST)
        Image.fromarray(cv2.resize(np.hstack([np.clip(g.astype(np.float32) * 2, 0, 255), b]).astype(np.uint8), (1400, 700), interpolation=cv2.INTER_AREA)).save(f[:-6] + ".jpg", quality=88)
    return max(moved), 100 * good.mean(), q[good].mean(), np.percentile(q[good], 99), s[good].mean(), np.percentile(s[good], 99), 100 * (s[good] > 1).mean(), jumps(m, good), m.mean()


def cam_yaw(log): m = re.findall(rb"place: James at (-?\d+) (-?\d+) -?\d+; camera at \S+ \S+ \S+ yaw (-?\d+)", open(log, "rb").read()[-20000:]); return int(m[-1][2]) if m else None


if __name__ == "__main__":
    import shimburst as s, ue
    out, k = sys.argv[1], sys.argv[2]; x, y, z, want = PLACES[k]; want += int(os.environ.get("TURN_BY", "0")); os.makedirs(out, exist_ok=True)
    sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[3:] if a != "--mend"] or SETS
    off = {c: v for c, v in FRESH.items() if not same(s.now_is(c), v)}
    if off and "--mend" in sys.argv: keep = open(s.CV, "rb").read(); open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %g\n" % i for i in off.items()).encode()); time.sleep(2.5); open(s.CV, "wb").write(keep); time.sleep(1.5); off = {c: v for c, v in FRESH.items() if not same(s.now_is(c), v)}
    if off: raise SystemExit("not as after a start (add --mend): %s" % {c: s.now_is(c) for c in off})
    base = {c: s.now_is(c) for c in sorted({c for _, d in sets for c in d})}; gone = [c for c, v in base.items() if v is None]; print("the game's now:", base, "NOT KNOWN: %s" % gone if gone else "")
    sets = [(t, d) for t, d in sets if not any(c in gone for c in d)]; base = {c: v for c, v in base.items() if v is not None}; keep = open(s.CV, "rb").read(); p = ue.pawn(); files = []
    try:
        open(s.OFF, "w").write("shimplace\n"); open(s.TURN, "w").write("0 0\n"); ue.setloc(p, x, y, z); ue.call(p, "SetActorHiddenInGame", {"bNewHidden": True}); time.sleep(3.0); turn = (want - (cam_yaw(s.LOG) or 0) + 180) % 360 - 180
        open(s.TURN, "w").write("%d 0 0.5 1\n" % turn); time.sleep(2.5); print("place %s: turned by %d, the camera now looks %s, wanted %d" % (k, turn, cam_yaw(s.LOG), want), flush=True)
        for rd in (1, 2):
            for tag, d in sets:
                open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (c, d.get(c, "%g" % v)) for c, v in base.items()).encode()); time.sleep(SETTLE); f = os.path.join(out, "p%s-%s-%d.npy" % (k, tag, rd)); np.save(f, s.burst()); files.append((tag, rd, f))
    finally:
        # a line taken out of the file leaves its last value in the game (2026-12-30: "base" of a second run stood at 32): first the old values, then the file
        open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %g\n" % i for i in base.items()).encode()); time.sleep(2.5); print("back to:", {c: s.now_is(c) for c in base}, flush=True); open(s.CV, "wb").write(keep); [os.remove(f) for f in (s.ASK, s.TURN, s.OFF) if os.path.exists(f)]; ue.call(p, "SetActorHiddenInGame", {"bNewHidden": False})
    print("pictures taken", time.strftime("%H:%M:%S"), flush=True)
    with ProcessPoolExecutor(4) as ex:
        for (tag, rd, _), v in zip(files, ex.map(read, [f for _, _, f in files])): print("%-10s %d  moved %.1f, %2.0f %% usable | QUICK %.3f, worst %.2f | SLOW %.3f, worst %.2f, over 1 %%: %.1f %% | JUMP %.1f | light %.0f" % ((tag, rd) + v), flush=True)
    if not os.environ.get("KEEP"): [os.remove(f) for _, _, f in files]
