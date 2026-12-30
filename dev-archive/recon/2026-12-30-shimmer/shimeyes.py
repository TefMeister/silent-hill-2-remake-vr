"""shimeyes.py <out folder> <garage|corridor|gap> <rounds> [name:setting=value,...]...: do both eyes get the same light, and are there white spots? [ID SH2-082, SH2-091]
Tefa, 2026-12-31, b220 worn: "that eye difference in shade", "white spots in them as well". James is set where he stood, the view is held still, 4 s to settle, then per set:
6 pictures of both eyes at the same moment (eyeshot, before DLSS), averaged and laid over each other (eyediff.py): how much of the shared picture is lit differently; and 36 finished pictures of the
left eye (eyeburst): SPARKS = points that are for a moment 20 levels or more above their own usual brightness, per 1000 points. <place>-<set>.jpg: left | right laid over | red = right eye brighter.
Never in a person's own game: it moves James and changes settings; all put back at the end. Not to be tried, they crash the game: r.Lumen.ScreenProbeGather 0, ...ReferenceMode, ...ClearHistoryEveryFrame."""
import os, sys, time
sys.dont_write_bytecode = True
import numpy as np, cv2
import shimplace as sp, eyediff as e
PLACES = {"garage": (-8077, 30845, 102, 34), "corridor": (-8658, 29998, 102, 150), "gap": (-8066, 30840, 105, 18)}


def sparks(p): p = p.astype(np.float32); return 1000 * float(((p - np.median(p, 0)).max(0) > 20).mean())


def both(eyeshot, n=6):
    out = []
    for _ in range(n):
        if not eyeshot.take(8.0): raise SystemExit("no picture of both eyes came")
        out.append(cv2.imread(eyeshot.BMP, 0).astype(np.float32))
    m = np.mean(out, 0); w = m.shape[1] // 2; return m[:, :w], m[:, w:]


if __name__ == "__main__":
    import shimburst as s, ue, eyeshot
    out, k, rounds = sys.argv[1], sys.argv[2], int(sys.argv[3]); x, y, z, want = PLACES[k]; os.makedirs(out, exist_ok=True)
    sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[4:]] or [("base", {})]
    wrong = {c: s.now_is(c) for c, v in sp.FRESH.items() if not sp.same(s.now_is(c), v)}
    if wrong: raise SystemExit("not as after a start: %s" % wrong)
    base = {c: s.now_is(c) for c in sorted({c for _, d in sets for c in d})}; gone = [c for c, v in base.items() if v is None]; print("now:", {c.replace("r.Lumen.", ""): v for c, v in base.items()}, "NOT KNOWN, left out: %s" % gone if gone else "", flush=True)
    sets = [(t, d) for t, d in sets if not any(c in gone for c in d)]; base = {c: v for c, v in base.items() if v is not None}; keep = open(s.CV, "rb").read(); p = ue.pawn(); had = os.path.exists(eyeshot.ASK)
    put = lambda d: open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (c, d.get(c, "%g" % v)) for c, v in base.items()).encode())
    try:
        open(s.OFF, "w").write("shimeyes\n"); open(s.TURN, "w").write("0 0\n"); ue.setloc(p, x, y, z); ue.call(p, "SetActorHiddenInGame", {"bNewHidden": True}); time.sleep(3.0); turn = (want - (sp.cam_yaw(s.LOG) or 0) + 180) % 360 - 180; open(s.TURN, "w").write("%d 0\n" % turn); time.sleep(2.0)
        for rd in range(1, rounds + 1):
            for tag, d in sets:
                put(d); time.sleep(4.0); l, r = both(eyeshot); f, lay = e.compare(l, r); print("%-9s %d  %s | light %2.0f / %2.0f | sparks %.1f" % (tag, rd, e.line(f), l.mean(), r.mean(), sparks(s.burst())), flush=True)
                if rd == 1:
                    v = np.nan_to_num(f); a = np.clip(np.abs(v) / 25, 0, 1)[..., None]; g = lambda q: np.dstack([np.clip(q, 0, 255)] * 3); c = g(l * 0.6) * (1 - a) + a * np.where(v[..., None] > 0, (0, 40, 255), (255, 80, 0)); c[~np.isfinite(f)] *= 0.4
                    cv2.imwrite(os.path.join(out, "%s-%s.jpg" % (k, tag)), np.hstack([g(l * 1.3), g(lay * 1.3), c]).astype(np.uint8))
    finally:
        put({}); time.sleep(2.5); print("back to:", all(sp.same(s.now_is(c), v) for c, v in base.items())); open(s.CV, "wb").write(keep); [os.remove(f) for f in (s.ASK, s.TURN, s.OFF) + (() if had else (eyeshot.ASK,)) if os.path.exists(f)]; ue.call(p, "SetActorHiddenInGame", {"bNewHidden": False})
