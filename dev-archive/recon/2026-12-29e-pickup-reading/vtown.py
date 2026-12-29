"""vtown.py <exe> <vtable-rva> [lo hi]: the slots of a virtual table whose code lies in the game's own range (default 1400000..2C00000)."""
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
x = Exe(sys.argv[1]); v = int(sys.argv[2], 16)
lo, hi = (int(a, 16) for a in (sys.argv[3:5] or ("1400000", "2C00000")))
i = 0; out = []
while True:
    q = struct.unpack("<Q", x.read(v + i, 8))[0] - x.base
    if not 0x1000 <= q < 0x5F00000: break
    if lo <= q < hi: out.append("+%X=%X" % (i, q))
    i += 8
print("table exe+%X, %d slots:" % (v, i // 8), " ".join(out))
