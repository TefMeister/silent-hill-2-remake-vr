"""check_obj.py <folder> <parts.txt>: the objmesh.h rules in python (reads whole, corners clockwise = front agrees with
the normals, gun-sized), plus the whole gun's box from the parts text's pivots."""
import sys, os, math
folder, parts = sys.argv[1], sys.argv[2]
def sub(a,b): return [a[i]-b[i] for i in range(3)]
def cross(a,b): return [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]]
def dot(a,b): return sum(a[i]*b[i] for i in range(3))
piv = {}
for line in open(parts):
    w = line.split()
    if w and w[0].startswith("mesh"): piv[os.path.basename(w[8])] = [float(x) for x in w[2:5]]
glo, ghi, total, bad = [1e9]*3, [-1e9]*3, 0, 0
for name in sorted(piv):
    v, vn, tris, skipped = [], [], [], 0
    for line in open(os.path.join(folder, name)):
        w = line.split()
        if not w: continue
        if w[0] == "v": v.append([float(x) for x in w[1:4]])
        elif w[0] == "vn": vn.append([float(x) for x in w[1:4]])
        elif w[0] == "f":
            c = [(int(x.split("/")[0]), int(x.split("/")[2])) for x in w[1:]]
            if any(a < 1 or a > len(v) or n < 1 or n > len(vn) for a, n in c) or len(c) < 3: skipped += 1; continue
            for i in range(1, len(c)-1): tris.append((c[0], c[i], c[i+1]))
    front = back = degen = 0
    for a, b, c in tris:
        n = cross(sub(v[c[0]-1], v[a[0]-1]), sub(v[b[0]-1], v[a[0]-1]))   # objmesh.h front_normal: clockwise = front
        if math.sqrt(dot(n, n)) < 1e-9: degen += 1
        s = [vn[a[1]-1][i] + vn[b[1]-1][i] + vn[c[1]-1][i] for i in range(3)]
        if dot(n, s) >= 0: front += 1
        else: back += 1
    lo = [min(p[i] for p in v) for i in range(3)]; hi = [max(p[i] for p in v) for i in range(3)]
    unit = max(abs(math.sqrt(dot(n, n)) - 1) for n in vn)
    p = piv[name]
    for i in range(3): glo[i] = min(glo[i], lo[i]+p[i]); ghi[i] = max(ghi[i], hi[i]+p[i])
    total += len(tris); bad += back + skipped
    print("%-13s %4d v %4d vn %4d tris  front %4d back %d  degenerate %d  skipped %d  normal length off by %.4f  box %s .. %s  y-symmetric %s" % (
        name, len(v), len(vn), len(tris), front, back, degen, skipped, unit,
        " ".join("%.2f" % x for x in lo), " ".join("%.2f" % x for x in hi), abs(lo[1]+hi[1]) < 1e-3))
print("WHOLE GUN: %d triangles, box %s .. %s; length %.1f cm, origin to muzzle %.1f cm; faults %d" % (
    total, " ".join("%.2f" % x for x in glo), " ".join("%.2f" % x for x in ghi), ghi[0]-glo[0], ghi[0], bad))
