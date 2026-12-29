"""collected.py <file.bin> [...]: every pickup row in an unpacked save: its 16-byte id (Actor.Guid), where it lies, taken or not.
Row = id (16), data size (4), turn (4 doubles), place (3), scale (3), 1 (4), then the fields; bWasCollected is the first.
With several files it also names the pickups whose mark differs between two of them. Unpack with ../2026-12-29d-save-reading/unpack.py."""
import sys, os, struct, collections
key = b"bWasCollected\0"
def rows(p):
    d = open(p, "rb").read(); out = {}; i = -1
    while True:
        i = d.find(key, i + 1)
        if i < 0: return out
        q = i - 4 - 84                                   # start of the turn
        turn = struct.unpack_from("<4d", d, q)
        if abs(sum(v * v for v in turn) - 1) > 1e-3: print("   odd row at", i); continue
        v = d[d.find(b"BoolProperty\0", i, i + 40) + 13 + 8]
        out[d[q - 20:q - 4].hex()] = (v, struct.unpack_from("<3d", d, q + 32))
if __name__ == "__main__":
    A = {os.path.basename(p): rows(p) for p in sys.argv[1:]}
    for n, r in A.items(): print("%-46s rows %3d, taken %3d" % (n, len(r), sum(v[0] for v in r.values())))
    if len(A) == 1:
        for g, (v, p) in r.items(): print("  ", g, "taken" if v else "there", "%.0f %.0f %.0f" % p)
    seen = collections.defaultdict(dict)
    for n, r in A.items():
        for g, (v, p) in r.items(): seen[g][n] = v
    for g, m in seen.items():
        if len(set(m.values())) > 1: print("changes:", g, m)
