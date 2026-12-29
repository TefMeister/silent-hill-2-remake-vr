"""tables.py <exe> <word> [...]: every native-function table (name -> script entry) holding a function whose name contains a word."""
import sys, os, struct, re
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
import numpy as np
x = Exe(sys.argv[1]); d = x.data; tx = [s for s in x.secs if s[5]][0]
def text(p):
    r = p - x.base
    if not 0 < r < 0x10000000: return None
    o = x.rva2off(r)
    if not o: return None
    s = d[o:d.find(b"\0", o, o + 90)]
    return s.decode() if 2 < len(s) < 90 and re.fullmatch(rb"[\w ]+", s) else None
want = [w.lower().encode() for w in sys.argv[2:]]
# data section pairs (name ptr, code ptr): numpy over all 8-aligned qwords outside code
seen = set()
for name, va, vs, po, ps, ex in x.secs:
    if ex: continue
    a = np.frombuffer(d[po:po + ps // 8 * 8], dtype="<u8")
    lo, hi = x.base + tx[1], x.base + tx[1] + tx[2]
    code = (a >= lo) & (a < hi); ptr = (a > x.base) & (a < x.base + 0x10000000) & ~code
    idx = np.nonzero(ptr[:-1] & code[1:])[0]
    ok = {}
    for i in idx.tolist():
        t = text(int(a[i]))
        if t: ok[i] = t
    for i, t in ok.items():
        if i in seen or not any(w in t.lower().encode() for w in want): continue
        s = i
        while s - 2 in ok: s -= 2
        rows = []
        while s in ok: rows.append((ok[s], int(a[s + 1]) - x.base)); seen.add(s); s += 2
        print("table exe+%X" % (va + 8 * (s - 2 * len(rows)))); print("   " + "; ".join("%s=%X" % r for r in rows))
