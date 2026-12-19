"""rdgcmp.py A.tsv B.tsv : one whole frame from each list (from one SceneDepthZ to the next), compared by name and size"""
import sys, collections, difflib
def frame(path):
    rows = [l.rstrip("\n").split("\t") for l in open(path)][1:]
    starts = [i for i, r in enumerate(rows) if r[5] == "SceneDepthZ" and (len(r) < 7 or r[6] == "M")]
    a, b = starts[1], starts[2]
    return rows[a:b], len(starts)
def key(r):
    kind = r[6] if len(r) > 6 else "M"   # lists from b111 on carry the kind: T every picture, M made, R handed in
    if kind == "R": return "R %s %sx%s f%s" % (r[5], r[2], r[3], r[4][128:130])
    return "%s%s %sx%s f%s" % ("" if kind == "M" else kind + " ", r[5], r[2], r[3], r[4][-4:-2])
A, na = frame(sys.argv[1]); B, nb = frame(sys.argv[2])
print("frames in the lists:", na, nb, "| pictures in one frame:", len(A), len(B))
ka, kb = [key(r) for r in A], [key(r) for r in B]
ca, cb = collections.Counter(ka), collections.Counter(kb)
print("== only / more in A (%s)" % sys.argv[1][-14:])
for k in sorted(ca):
    if ca[k] != cb.get(k, 0): print("   %-70s A %d  B %d" % (k, ca[k], cb.get(k, 0)))
print("== only in B")
for k in sorted(cb):
    if k not in ca: print("   %-70s B %d" % (k, cb[k]))
if "--tall" in sys.argv:
    print("== pictures taller than the inner picture or of the upscaled width, in order (A)")
    for i, r in enumerate(A):
        if int(r[3]) > 1896 or int(r[2]) in (3072, 6144): print("   %5d thr %s %s %s" % (i, r[1], key(r), " ".join(r[7:9])))
if "--seq" in sys.argv:
    print("== order differences")
    for l in difflib.unified_diff(ka, kb, lineterm="", n=1):
        if not l.startswith(("---", "+++")): print("  ", l[:110])
