"""wirefit.py -- turns the game's merged power-line meshes into a table of straight wire pieces (row SH2-065).

    python wirefit.py <meshes dir> <table out> [--thick 30]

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


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) < 2:
        print(__doc__)
        return 2
    thick_out = 30.0
    if "--thick" in sys.argv:
        thick_out = float(sys.argv[sys.argv.index("--thick") + 1])
    src, dst = args[0], args[1]
    names = sorted(f for f in os.listdir(src) if f.endswith(".txt"))
    total_w = total_p = skipped = 0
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
            if not wires:
                continue
            out.write("mesh %s\n" % fn[:-4])
            for w in wires:
                for a, b in zip(w, w[1:]):
                    out.write("p %.1f %.1f %.1f %.1f %.1f %.1f\n" % (a + b))
                    total_p += 1
            total_w += len(wires)
    print("%d meshes, %d wires, %d pieces, %d small or thick groups left out -> %s" % (len(names), total_w, total_p, skipped, dst))
    return 0


if __name__ == "__main__":
    sys.exit(main())
