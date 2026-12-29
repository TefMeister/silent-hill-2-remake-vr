"""spawners.py <body.bin> [...]: the spawner manager's own list in an unpacked save.
One row: guid (16 bytes), three one-byte switches, tag, level package, level name, object path."""
import sys, struct, os
def fstr(b, p):
    n = struct.unpack_from("<i", b, p)[0]; p += 4
    if n == 0: return "", p
    if n < 0: return b[p:p - 2 * n - 2].decode("utf-16le"), p - 2 * n
    if n > 400: raise ValueError(n)
    return b[p:p + n - 1].decode("latin1"), p + n
def rows(b):
    s = b.find(b"SaiSpawnerManager\0")
    # the list: a count, then rows; found by trying every start until all rows read cleanly
    best = None
    for q in range(s, len(b) - 24):
        n = struct.unpack_from("<i", b, q)[0]
        if not 2 <= n <= 2000 or max(b[q + 20:q + 23]) > 9: continue
        p, out = q + 4, []
        try:
            for _ in range(n):
                g = b[p:p + 16]; f = tuple(b[p + 16:p + 19]); p += 19
                if max(f) > 9: raise ValueError
                t, p = fstr(b, p); pk, p = fstr(b, p); lv, p = fstr(b, p); ob, p = fstr(b, p)
                if not pk.startswith("/"): raise ValueError
                out.append((g.hex(), f, t, pk, ob))
        except Exception: continue
        return q, p, out
    return None
if __name__ == "__main__":
    for f in sys.argv[1:]:
        b = open(f, "rb").read(); r = rows(b)
        print("==", os.path.basename(f), "no list" if not r else "%d rows at %d..%d" % (len(r[2]), r[0], r[1]))
        for g, fl, t, pk, ob in (r[2] if r else []):
            print("  %s %s  %-14s %s : %s" % (g, "".join(map(str, fl)), t, pk.split("/")[-1], ob.replace("PersistentLevel.", "")))
