"""enums.py <word> [...]: the game's enums whose name holds the word, with their value names (from the mappings file, SH2_USMAP)."""
import os, struct, sys
d = open(os.environ["SH2_USMAP"], "rb").read()
magic, ver = struct.unpack_from("<HB", d, 0); o = 3
if ver >= 1:
    hv = struct.unpack_from("<i", d, o)[0]; o += 4
    if hv: o += 8; n = struct.unpack_from("<i", d, o)[0]; o += 4 + 20 * n + 4
comp, cs, ds = struct.unpack_from("<BII", d, o); o += 9; b = d[o:o + cs]
if comp == 2: import brotli; b = brotli.decompress(b)
if comp == 3: import zstandard; b = zstandard.ZstdDecompressor().decompress(b, max_output_size=ds)
p = 0
def rd(f):
    global p
    v = struct.unpack_from("<" + f, b, p); p += struct.calcsize("<" + f); return v[0]
N = []
for _ in range(rd("I")):
    l = rd("H") if ver >= 2 else rd("B"); N.append(b[p:p + l].decode("latin1")); p += l
E = {}
for _ in range(rd("I")):
    e = N[rd("I")]; c = rd("H") if ver >= 3 else rd("B"); v = []
    for i in range(c):
        x = rd("Q") if ver >= 4 else i
        v.append((x, N[rd("I")]))
    E[e] = v
for w in sys.argv[1:]:
    for e in E:
        if w.lower() in e.lower(): print(e, E[e])
