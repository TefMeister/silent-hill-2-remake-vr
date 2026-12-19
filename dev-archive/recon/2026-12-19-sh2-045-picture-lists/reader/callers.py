"""callers.py <exe> <target-hex>... [--grep HEXIMM] : every E8/E9 rel32 to a target, grouped by containing function
(.pdata chunk). With --grep, also report whether the containing chunk contains the given 32-bit displacement bytes
(e.g. a view field offset)."""
import sys, os, importlib.util, struct
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
args = sys.argv[1:]
grep = []
if "--grep" in args:
    i = args.index("--grep")
    grep = [int(x, 16) for x in args[i + 1].split(",")]
    args = args[:i]
exe, targets = args[0], [int(a, 16) for a in args[1:]]
sys.argv = [sys.argv[0], exe, "0"]
spec = importlib.util.spec_from_file_location("fnmod", os.path.join(here, "fn.py"))
fn = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fn)
res = {}
for s in fn.pe.sections:
    if not (s.Characteristics & 0x20000000):
        continue
    raw = fn.data[s.PointerToRawData:s.PointerToRawData + s.SizeOfRawData]
    sva = fn.BASE + s.VirtualAddress
    a = np.frombuffer(raw, dtype=np.uint8)
    n = len(a) - 5
    d = (a[1:n + 1].astype(np.int64) | (a[2:n + 2].astype(np.int64) << 8) | (a[3:n + 3].astype(np.int64) << 16) | (a[4:n + 4].astype(np.int64) << 24))
    d = np.where(d >= 2**31, d - 2**32, d)
    tgt = sva + np.arange(n, dtype=np.int64) + 5 + d
    op = a[:n]
    for t in targets:
        for i in np.nonzero((tgt == t) & ((op == 0xE8) | (op == 0xE9)))[0]:
            v = sva + int(i)
            c = fn.chunk_of(v)
            key = c[0] if c else v
            res.setdefault(key, []).append((v, t, c))
for k in sorted(res):
    c = res[k][0][2]
    extra = ""
    if c and grep:
        body = fn.read(c[0], c[1] - c[0])
        hits = [hex(g) for g in grep if struct.pack("<I", g) in body]
        extra = " has:" + ",".join(hits) if hits else ""
    print("%x (len %s): %s%s" % (k, hex(c[1] - c[0]) if c else "?", " ".join("%x->%x" % (v, t) for v, t, _ in res[k]), extra))
