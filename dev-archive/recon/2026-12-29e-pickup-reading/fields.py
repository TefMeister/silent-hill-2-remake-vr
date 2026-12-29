"""fields.py <exe> <field> [...]: each record of a native field: offset in its object, SaveGame mark, and its neighbours (to tell the class)."""
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
x = Exe(sys.argv[1]); d = x.data
def text(p):
    o = x.rva2off(p - x.base) if 0 < p - x.base < 0x10000000 else None
    if not o: return None
    s = d[o:d.find(b"\0", o, o + 90)]
    return s.decode() if 0 < len(s) < 90 and all(32 <= c < 127 for c in s) else None
def rec(r):
    o = x.rva2off(r); n, nt, fl, gen = struct.unpack_from("<QQQI", d, o); t = text(n)
    if not t or not fl or gen > 0xff: return None
    return t, fl, gen, struct.unpack_from("<I", d, o + 56)[0], struct.unpack_from("<Q", d, o + 56)[0]
def around(r):
    a = [];
    for s in range(-6 * 0x50, 6 * 0x50 + 8, 8):
        q = None
        try: q = rec(r + s)
        except Exception: pass
        if q: a.append("%s%s@%X" % ("*" if q[1] & 0x1000000 else "", q[0], q[3]))
    return a
for name in sys.argv[2:]:
    pat = b"\0" + name.encode() + b"\0"; k = -1
    while True:
        k = d.find(pat, k + 1)
        if k < 0: break
        ptr = struct.pack("<Q", x.base + x.off2rva(k + 1)); j = -1
        while True:
            j = d.find(ptr, j + 1)
            if j < 0: break
            if j % 8: continue
            r = x.off2rva(j); q = rec(r)
            if q: print("%s exe+%X flags %X%s gen %02X off %X | %s" % (name, r, q[1], " SAVE" if q[1] & 0x1000000 else "", q[2], q[3], " ".join(around(r))))
