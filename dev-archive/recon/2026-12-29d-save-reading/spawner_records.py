"""spawner_records.py <body.bin>: what the save stores of each spawner ACTOR (its own record, not the manager's row).
A record = guid, transform, the marked fields as tagged properties up to 'None', then its components the same way.
Found by the field name '_AutoSpawn' followed by a BoolProperty; the guid is looked up in the manager's list."""
import sys, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from spawners import rows, fstr
def props(b, p, depth=0):
    """tagged properties from p; returns (list of (name, type, value), next)"""
    out = []
    while True:
        n, p = fstr(b, p)
        if n == "None": return out, p
        t, p = fstr(b, p); size, idx = struct.unpack_from("<iI", b, p); p += 8
        extra = ""
        if t == "BoolProperty": v = b[p]; p += 1
        elif t in ("StructProperty",): extra, p = fstr(b, p); p += 16
        elif t in ("ByteProperty", "EnumProperty", "ArrayProperty", "SetProperty"): extra, p = fstr(b, p)
        elif t == "MapProperty": a, p = fstr(b, p); c, p = fstr(b, p); extra = a + "," + c
        hg = b[p]; p += 1
        if hg: p += 16
        raw = b[p:p + size]; p += size
        if t == "BoolProperty": pass
        elif t == "IntProperty": v = struct.unpack("<i", raw)[0]
        elif t == "Int8Property": v = struct.unpack("<b", raw)[0]
        elif t == "FloatProperty": v = round(struct.unpack("<f", raw)[0], 4)
        elif t in ("NameProperty", "StrProperty", "EnumProperty"): v = fstr(raw, 0)[0]
        elif t == "ByteProperty": v = raw[0] if size == 1 else fstr(raw, 0)[0]
        elif t == "SoftObjectProperty":
            try: v, q = fstr(raw, 0); w, q = fstr(raw, q); x, q = fstr(raw, q); v = v + "." + w + ":" + x
            except Exception: v = raw.hex()
        else: v = "%s %d bytes %s" % (extra, size, raw[:48].hex() + (".." if size > 48 else ""))
        out.append((n, t, v))

if __name__ == "__main__":
    b = open(sys.argv[1], "rb").read(); r = rows(b)
    known = {bytes.fromhex(g): "%s %s : %s" % ("".join(map(str, fl)), pk.split("/")[-1], ob[16:]) for g, fl, t, pk, ob in (r[2] if r else []) if g.strip("0")}
    start = 0
    while True:
        i = b.find(b"\x0b\0\0\0_AutoSpawn\0\x0d\0\0\0BoolProperty\0", start)
        if i < 0: break
        start = i + 10
        # earliest start within 1500 bytes from which the list reads cleanly past i
        got = None
        for q in range(max(0, i - 1500), i + 1):
            n = struct.unpack_from("<i", b, q)[0]
            if not 2 < n < 64: continue
            try: l, e = props(b, q)
            except Exception: continue
            if e > i and any(x[0] == "_AutoSpawn" for x in l): got = (q, e, l); break
        q, e, l = got
        # the guid sits before the transform: 16 guid + 4 + 1 + 80 transform + 4 + 4
        head = b[q - 240:q]
        who = next((v for g, v in known.items() if g in head), None)
        x = struct.unpack_from("<10d", b, q - 8 - 80 )
        print("@%d %s\n   before: %s" % (q, who or "guid not in the manager's list", b[q - 120:q].hex()))
        print("   " + "; ".join("%s=%s" % (n, v) for n, t, v in l))
        print("   after: %s" % b[e:e + 60].hex())
