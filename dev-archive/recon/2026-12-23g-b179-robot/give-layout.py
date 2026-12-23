"""give-layout.py <in.obj> <out.obj>: a simple picture layout for a model that has none: seen from the side, 10 cm = the whole picture.
Every face corner gets its own place in the picture (vt), from the two longest directions of the model."""
import sys
v, out = [], []
L = open(sys.argv[1], encoding="utf-8", errors="replace").read().splitlines()
for l in L:
    if l.startswith("v "): v.append([float(x) for x in l.split()[1:4]])
size = [max(p[i] for p in v) - min(p[i] for p in v) for i in range(3)]
a, b = sorted(range(3), key=lambda i: -size[i])[:2]
k = 1.0 / (10.0 if max(size) > 3 else 0.10)          # the file is in cm or in m
vt = ["vt %.5f %.5f" % (p[a] * k, p[b] * k) for p in v]
done = False
for l in L:
    if l.startswith("vt "): sys.exit("it has a layout already")
    if l.startswith("f ") and not done: out += vt; done = True
    if l.startswith("f "):
        cs = []
        for c in l.split()[1:]:
            q = c.split("/"); cs.append("%s/%s%s" % (q[0], q[0], "/" + q[2] if len(q) > 2 and q[2] else ""))
        l = "f " + " ".join(cs)
    out.append(l)
open(sys.argv[2], "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n")
print(sys.argv[1].replace("\\", "/").split("/")[-1], "size", [round(x, 3) for x in size], "corners", len(vt))
