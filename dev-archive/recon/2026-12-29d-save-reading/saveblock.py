"""saveblock.py <exe> <from-rva> <to-rva>: every property record in a stretch of the exe's reflection data, SaveGame ones marked *."""
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
x = Exe(sys.argv[1]); a, z = int(sys.argv[2], 16), int(sys.argv[3], 16)
def text(p):
    o = x.rva2off(p - x.base) if 0 < p - x.base < 0x10000000 else None
    if not o: return None
    s = x.data[o:o + 80].split(b"\0")[0]
    return s.decode() if s and all(32 <= c < 127 for c in s) else None
for r in range(a, z, 8):
    b = x.read(r, 80)
    n, nt, fl, gen, ob = struct.unpack_from("<QQQII", b)
    t = text(n)
    if t and fl and not fl >> 60 and fl > 0x10000000000 and gen < 0x100 and (nt == 0 or text(nt)):
        print("exe+%X %s %-34s flags %016X gen %02X raw %s" % (r, "*" if fl & 0x1000000 else " ", t, fl, gen, b[28:64].hex()))
