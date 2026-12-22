"""wirefit.py -- turns the game's merged power-line meshes into a table of straight wire pieces (row SH2-065).

    python wirefit.py <meshes dir> <table out> [--thick 30]
    python wirefit.py <meshes dir> <spans out> --spans      "s x0 y0 z0 x2 y2 z2 sx sy sz": a hanging span, chord P0..P2
                                                            plus the sag S at its middle: B(u) = P0 + u(P2-P0) + 4u(1-u)S
                                                            (read by wirepaint.cpp; note 2026-12-22)

<meshes dir> holds wiremesh's dumps (one text file per MERGED_CableConnect mesh: "v x y z" lines, then "f a b c").
Each mesh holds several wires of a stretch of town. Steps per mesh:
  1. vertices at the same spot are one (the texture seams split them), triangles join them: each joined group is one
     piece of geometry (a wire's tube, or a clamp or insulator).
  2. a group counts as a wire when it is long (over MIN_LEN_CM) and thin (under MAX_THICK_CM across).
  3. the wire's centre line: the group's points are sorted along its own horizontal run and cut into a few bins
     (one per BIN_CM, between 2 and MAX_BINS); each bin's mean point is a corner of the line, so the sag is kept.
Output, read by the plugin (wirestandin.cpp) from the mod's profile folder:
    thick 30
    mesh MERGED_CableConnect_BP_Lv_EastCity_13_Static
    p x1 y1 z1 x2 y2 z2          one straight piece, in the mesh's own space, centimetres
The table is made from the user's own game files on their own PC: it never goes into the repo.
"""
import math, os, sys

MIN_LEN_CM = 150.0     # shorter groups are clamps, insulators, stubs
MAX_THICK_CM = 45.0    # thicker groups are not wires (a pole, a box); 2026-12-21: real 22 m wires measure 20-35 cm (low-detail tubes, steep ends)
BIN_CM = 250.0         # one corner of the centre line per 2.5 m of wire
MAX_BINS = 64          # a 160 m wire still gets a corner every 2.5 m
SLICE_CM = 40.0        # thickness is measured across 40 cm slices, so a wire's sag does not count as thickness
EVEN_CM = 0.0          # --bin N: the line resampled into equal N cm pieces (0 = the bin corners as they are)
WELD_CM = 0.05         # vertices closer than this are the same vertex


def read(path):
    vs, fs = [], []
    with open(path, encoding="utf-8") as f:
        for line in f:
            if line.startswith("v "):
                _, x, y, z = line.split()
                vs.append((float(x), float(y), float(z)))
            elif line.startswith("f "):
                _, a, b, c = line.split()
                fs.append((int(a), int(b), int(c)))
    return vs, fs


class Groups:
    def __init__(self, n):
        self.up = list(range(n))

    def top(self, a):
        while self.up[a] != a:
            self.up[a] = self.up[self.up[a]]
            a = self.up[a]
        return a

    def join(self, a, b):
        a, b = self.top(a), self.top(b)
        if a != b:
            self.up[b] = a


def groups_of(vs, fs):
    g = Groups(len(vs))
    seen = {}
    for i, (x, y, z) in enumerate(vs):
        k = (round(x / WELD_CM), round(y / WELD_CM), round(z / WELD_CM))
        if k in seen:
            g.join(seen[k], i)
        else:
            seen[k] = i
    for a, b, c in fs:
        if a < len(vs) and b < len(vs) and c < len(vs):
            g.join(a, b)
            g.join(a, c)
    out = {}
    for i in range(len(vs)):
        out.setdefault(g.top(i), []).append(vs[i])
    return list(out.values())


def run_axis(pts):
    """the group's main horizontal direction (2x2 spread), or its height when it hangs straight down"""
    n = len(pts)
    mx = sum(p[0] for p in pts) / n
    my = sum(p[1] for p in pts) / n
    sxx = sum((p[0] - mx) ** 2 for p in pts)
    syy = sum((p[1] - my) ** 2 for p in pts)
    sxy = sum((p[0] - mx) * (p[1] - my) for p in pts)
    ang = 0.5 * math.atan2(2 * sxy, sxx - syy)
    ax = (math.cos(ang), math.sin(ang), 0.0)
    spread_h = math.sqrt(max(sxx, syy) / n)
    mz = sum(p[2] for p in pts) / n
    spread_v = math.sqrt(sum((p[2] - mz) ** 2 for p in pts) / n)
    if spread_v > 3 * spread_h:   # a drop wire hanging down
        ax = (0.0, 0.0, 1.0)
    return ax


def centre_line(pts):
    ax = run_axis(pts)
    t = [p[0] * ax[0] + p[1] * ax[1] + p[2] * ax[2] for p in pts]
    lo, hi = min(t), max(t)
    span = hi - lo
    if span < MIN_LEN_CM:
        return None
    # thickness: the widest spread across the run within one short slice, over all slices
    bins = max(2, min(MAX_BINS, int(round(span / BIN_CM))))
    slots = [[] for _ in range(bins)]
    for p, tt in zip(pts, t):
        k = min(bins - 1, int((tt - lo) / span * bins))
        slots[k].append(p)
    corners = []
    for s in slots:
        if s:
            corners.append(tuple(sum(p[i] for p in s) / len(s) for i in range(3)))
    # thickness: the widest spread across the run within one short slice (the 2026-12-21 first run measured it per
    # 2.5 m bin, where a sagging wire's curve counted as thickness and every long wire was thrown away)
    fine = {}
    for p, tt in zip(pts, t):
        fine.setdefault(int((tt - lo) / SLICE_CM), []).append(p)
    thick = 0.0
    for s in fine.values():
        c = tuple(sum(p[i] for p in s) / len(s) for i in range(3))
        for p in s:
            d = [p[i] - c[i] for i in range(3)]
            along = d[0] * ax[0] + d[1] * ax[1] + d[2] * ax[2]
            thick = max(thick, 2 * math.sqrt(max(0.0, d[0] ** 2 + d[1] ** 2 + d[2] ** 2 - along ** 2)))
    if len(corners) < 2:
        return None
    # the line runs to the wire's real ends, not to the first and last bin's middles
    def end(tt):
        near = [p for p, q in zip(pts, t) if abs(q - tt) < 5.0]
        return tuple(sum(p[i] for p in near) / len(near) for i in range(3))
    corners[0] = end(lo)
    corners[-1] = end(hi)
    return corners, thick, span


WORST = []            # --spans: each span's worst miss, for the report
TWIN_CM = 15.0         # a wire running this close to one already kept, over most of its length, is left out


def drop_twins(wires):
    """2026-12-21 (Tefa: "the leftmost wire is thicker than the rest"): two wires a few cm apart reflect as one fat line;
    keep the first, drop the other when most of its points lie within TWIN_CM of a kept wire"""
    kept, grid, twins = [], {}, 0
    def key(p):
        return (int(p[0] // TWIN_CM), int(p[1] // TWIN_CM), int(p[2] // TWIN_CM))
    for w in wires:
        pts = even(w, 50.0)
        near = 0
        for p in pts:
            k = key(p)
            hit = False
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    for dz in (-1, 0, 1):
                        for q in grid.get((k[0] + dx, k[1] + dy, k[2] + dz), ()):
                            if math.dist(p, q) < TWIN_CM:
                                hit = True
                                break
                        if hit: break
                    if hit: break
                if hit: break
            near += hit
        if near > 0.5 * len(pts):
            twins += 1
            continue
        kept.append(w)
        for p in pts:
            grid.setdefault(key(p), []).append(p)
    return kept, twins


GAPS = False           # --gaps: each piece carries its gap to an earlier wire (the plugin thins bunches by distance)
MERGE_CM = 0.0         # --merge N: a piece whose length lies within N cm of a piece already kept is left out


def drop_close_pieces(pieces, near_cm):
    """2026-12-21 (Tefa: "the wires that are close together they come out as one fat wire"): the blocky reflection blurs
    wires a few tens of cm apart into one fat line; where two run that close, only the first is kept for that stretch"""
    if near_cm <= 0:
        return pieces, 0
    grid, kept, dropped = {}, [], 0
    def key(p):
        return (int(p[0] // near_cm), int(p[1] // near_cm), int(p[2] // near_cm))
    def near(p):
        k = key(p)
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                for dz in (-1, 0, 1):
                    for q in grid.get((k[0] + dx, k[1] + dy, k[2] + dz), ()):
                        if math.dist(p, q) < near_cm:
                            return True
        return False
    for a, b in pieces:
        probe = [a, tuple((a[i] + b[i]) / 2 for i in range(3)), b]
        if all(near(p) for p in probe):
            dropped += 1
            continue
        kept.append((a, b))
        for t in (0.0, 0.25, 0.5, 0.75, 1.0):
            p = tuple(a[i] + (b[i] - a[i]) * t for i in range(3))
            grid.setdefault(key(p), []).append(p)
    return kept, dropped


def neighbour_gaps(pieces_by_wire):
    """2026-12-21 (Tefa: close wires near James fine, far ones "blended together again"): each piece's distance to the
    nearest piece of an EARLIER wire (999 = none within 150 cm). The plugin hides a piece when that gap is smaller than
    what the reflection blurs together at the piece's distance from James, so the first wire of a bunch always stays."""
    R = 150.0
    grid, out = {}, []
    def key(p):
        return (int(p[0] // R), int(p[1] // R), int(p[2] // R))
    for wi, pieces in enumerate(pieces_by_wire):
        res = []
        for a, b in pieces:
            probe = [a, tuple((a[i] + b[i]) / 2 for i in range(3)), b]
            # the piece counts as close only when all of it is close: the largest of the three probes' gaps
            gaps = []
            for p in probe:
                k = key(p)
                best = 999.0
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        for dz in (-1, 0, 1):
                            for q in grid.get((k[0] + dx, k[1] + dy, k[2] + dz), ()):
                                best = min(best, math.dist(p, q))
                gaps.append(best)
            res.append(((a, b), min(999.0, max(gaps))))
        out.append(res)
        for a, b in pieces:
            for t in (0.0, 0.25, 0.5, 0.75, 1.0):
                p = tuple(a[i] + (b[i] - a[i]) * t for i in range(3))
                grid.setdefault(key(p), []).append(p)
    return out


def even(corners, step):
    """the wire's line cut into equal pieces of about `step` cm along its length (2026-12-21: every bar stretched the same)"""
    seg = [math.dist(a, b) for a, b in zip(corners, corners[1:])]
    total = sum(seg)
    n = max(1, int(round(total / step)))
    out, k, acc = [corners[0]], 0, 0.0
    for i in range(1, n):
        want = total * i / n
        while k < len(seg) - 1 and acc + seg[k] < want:
            acc += seg[k]; k += 1
        t = (want - acc) / seg[k] if seg[k] > 0 else 0.0
        a, b = corners[k], corners[k + 1]
        out.append(tuple(a[j] + (b[j] - a[j]) * t for j in range(3)))
    out.append(corners[-1])
    return out


PIECES = 0            # --pieces N: each wire as N long straight pieces following its sag (0 = off)
PIECES_SHORT_CM = 600.0   # a wire shorter than this hangs almost straight: one piece
PIECES_MAX_CM = 1200.0    # no piece longer than this, so a run that crosses poles keeps its corners


def few(corners):
    """2026-12-21 (Tefa, in the headset): "made out of 3 thinnest parts imaginable ... a 3 piece wire, to mimic the
    hanging, slightly curved nature of the real ones". Few long bars instead of a chain of 1 m ones: fewer ends, so
    fewer of the rounded-off ends that broke the 1 m chain into ovals in the puddles."""
    total = sum(math.dist(a, b) for a, b in zip(corners, corners[1:]))
    if total < PIECES_SHORT_CM:
        n = 1
    else:
        n = max(PIECES, int(math.ceil(total / PIECES_MAX_CM)))
    return even(corners, total / n)


SPANS = False          # --spans: each wire as hanging spans (chord + sag) for the painted reflection (wirepaint.cpp)
SPAN_TOL_CM = 3.0      # a span is split where the wire lies further than this from its chord-plus-sag shape
SPAN_MIN_CM = 150.0    # no span shorter than this is split again


def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def fit_span(cs):
    """corners cs as B(u) = P0 + u C + 4u(1-u) S, u = the corner's place along the chord: (P0, P2, S, worst miss, its index)"""
    p0, p2 = cs[0], cs[-1]
    c = sub(p2, p0)
    cc = dot(c, c)
    if cc <= 0.0:
        return p0, p2, (0.0, 0.0, 0.0), 0.0, 0
    us = [dot(sub(q, p0), c) / cc for q in cs]
    ws = [4.0 * u * (1.0 - u) for u in us]
    rs = [tuple(q[i] - p0[i] - u * c[i] for i in range(3)) for q, u in zip(cs, us)]
    den = sum(w * w for w in ws)
    s = tuple(sum(w * r[i] for w, r in zip(ws, rs)) / den for i in range(3)) if den > 1e-9 else (0.0, 0.0, 0.0)
    worst, at = 0.0, 0
    for k, (w, r) in enumerate(zip(ws, rs)):
        e = math.sqrt(sum((r[i] - w * s[i]) ** 2 for i in range(3)))
        if e > worst:
            worst, at = e, k
    return p0, p2, s, worst, at


def spans_of(cs, out):
    p0, p2, s, worst, at = fit_span(cs)
    if worst > SPAN_TOL_CM and len(cs) >= 5 and math.dist(p0, p2) > 2 * SPAN_MIN_CM:
        at = min(max(at, 2), len(cs) - 3)
        spans_of(cs[:at + 1], out)
        spans_of(cs[at:], out)
        return
    out.append((p0, p2, s, worst))


def main():
    args = []
    skip = False
    for a in sys.argv[1:]:
        if skip: skip = False; continue
        if a in ("--bin", "--thick", "--merge", "--pieces"): skip = True; continue
        args.append(a)
    if len(args) < 2:
        print(__doc__)
        return 2
    thick_out = 30.0
    global BIN_CM, MAX_BINS
    if "--bin" in sys.argv:   # 2026-12-21 (Tefa: "make near and far away, and shorter and longer ones look the same thickness"):
        BIN_CM = float(sys.argv[sys.argv.index("--bin") + 1])   # equal short pieces = every bar stretched the same
        MAX_BINS = 100000
        global EVEN_CM
        EVEN_CM = BIN_CM
    global MERGE_CM, GAPS, PIECES
    if "--pieces" in sys.argv:
        PIECES = int(sys.argv[sys.argv.index("--pieces") + 1])
    GAPS = "--gaps" in sys.argv
    global SPANS
    SPANS = "--spans" in sys.argv
    if SPANS:
        BIN_CM = 100.0
        MAX_BINS = 100000
    if "--merge" in sys.argv:
        MERGE_CM = float(sys.argv[sys.argv.index("--merge") + 1])
    if "--thick" in sys.argv:
        thick_out = float(sys.argv[sys.argv.index("--thick") + 1])
    src, dst = args[0], args[1]
    names = sorted(f for f in os.listdir(src) if f.endswith(".txt"))
    total_w = total_p = skipped = total_twins = total_close = 0
    with open(dst, "w", encoding="utf-8", newline="\n") as out:
        out.write("# wire pieces for the power-line stand-ins (SH2-065), made by wirefit.py from the user's own game files\n")
        out.write("thick %g\n" % thick_out)
        for fn in names:
            vs, fs = read(os.path.join(src, fn))
            wires = []
            for grp in groups_of(vs, fs):
                r = centre_line(grp)
                if r is None:
                    skipped += 1
                    continue
                corners, thick, span = r
                if thick > MAX_THICK_CM:
                    skipped += 1
                    continue
                wires.append(corners)
            wires, twins = drop_twins(wires)
            total_twins += twins
            if not wires:
                continue
            by_wire = []
            for w in wires:
                if PIECES > 0:
                    w = few(w)
                elif EVEN_CM > 0:
                    w = even(w, EVEN_CM)
                by_wire.append(list(zip(w, w[1:])))
            out.write("mesh %s\n" % fn[:-4])
            if SPANS:
                for w in wires:
                    sp = []
                    spans_of(w, sp)
                    for p0, p2, sg, miss in sp:
                        out.write("s %.1f %.1f %.1f %.1f %.1f %.1f %.2f %.2f %.2f\n" % (p0 + p2 + sg))
                        total_p += 1
                        WORST.append(miss)
                total_w += len(wires)
                continue
            if GAPS:
                for res in neighbour_gaps(by_wire):
                    for (a, b), gap in res:
                        out.write("p %.1f %.1f %.1f %.1f %.1f %.1f %.0f\n" % (a + b + (gap,)))
                        total_p += 1
            else:
                pieces = [pc for w in by_wire for pc in w]
                pieces, dropped = drop_close_pieces(pieces, MERGE_CM)
                total_close += dropped
                for a, b in pieces:
                    out.write("p %.1f %.1f %.1f %.1f %.1f %.1f\n" % (a + b))
                    total_p += 1
            total_w += len(wires)
    if SPANS and WORST:
        ws = sorted(WORST)
        print("spans: worst miss median %.2f cm, 95%% %.2f cm, max %.2f cm" % (ws[len(ws) // 2], ws[int(len(ws) * 0.95)], ws[-1]))
    print("%d meshes, %d wires, %d pieces, %d small or thick groups left out, %d twin wires dropped, %d pieces left out beside a close neighbour -> %s" % (len(names), total_w, total_p, skipped, total_twins, total_close, dst))
    return 0


if __name__ == "__main__":
    sys.exit(main())
