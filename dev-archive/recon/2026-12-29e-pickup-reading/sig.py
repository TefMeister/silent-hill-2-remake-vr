"""sig.py <exe> <FunctionName> [...]: the parameters of a native script-callable function, from its record in the exe
(name, then a list of property records). ret = return value, out = output, plus the function's own flags."""
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
x = Exe(sys.argv[1]); d = x.data
KIND = "Byte Int8 Int16 Int Int64 UInt16 UInt32 UInt64 UnsizedInt UnsizedUInt Float Double Bool SoftClass WeakObject LazyObject SoftObject Class Object Interface Name Str Array Map Set Struct Delegate MulticastInlineDelegate MulticastSparseDelegate Text Enum FieldPath LWC".split()
def rd(rva, f): return struct.unpack_from("<" + f, d, x.rva2off(rva))
def text(p):
    o = x.rva2off(p - x.base) if 0 < p - x.base < 0x10000000 else None
    if not o: return None
    s = d[o:d.find(b"\0", o, o + 90)]
    return s.decode() if 0 < len(s) < 90 and all(32 <= c < 127 for c in s) else None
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
            r = x.off2rva(j)
            try: nm, own, rep, size, props, cnt, obf, ffl = rd(r, "QQQQQiII")
            except Exception: continue
            if not (0 < props - x.base < 0x10000000 and 0 < cnt < 40): continue
            out = []
            try:
                for i in range(cnt):
                    q = rd(props - x.base + 8 * i, "Q")[0] - x.base; n, nt, fl, gen = rd(q, "QQQI")
                    t = text(n)
                    if t is None: raise ValueError
                    kd = gen & 0x3f; out.append("%s:%s%s%s" % (t, KIND[kd] if kd < len(KIND) else kd, " ret" if fl & 0x400 else " out" if fl & 0x100 else "", ""))
            except Exception: continue
            print("%s  size %d flags %08X (%s)" % (name, size, ffl, ", ".join(out)))
