"""saveflags.py <exe> <name> [...]: a native field's reflection record in the exe: its place in the object and whether it is
marked SaveGame (property flag 0x01000000). UE 5.1 FPropertyParams: name ptr, notify ptr, flags u64, gen flags u32, object flags u32,
array dim u32, then the offset (u16/u32). Read only."""
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
x = Exe(sys.argv[1]); d = x.data
for name in sys.argv[2:]:
    pat = b"\0" + name.encode() + b"\0"; k = -1; n = 0
    while True:
        k = d.find(pat, k + 1)
        if k < 0: break
        r = x.off2rva(k + 1)
        if r is None: continue
        ptr = struct.pack("<Q", x.base + r); j = -1
        while True:
            j = d.find(ptr, j + 1)
            if j < 0: break
            f = struct.unpack_from("<QQQIIIIII", d, j)
            rr = x.off2rva(j)
            if j % 8 or f[2] >> 60 or not f[2]: continue
            n += 1
            print("%-26s record exe+%X flags %016X %s gen %X arr/off %s" % (name, rr, f[2], "SAVEGAME" if f[2] & 0x01000000 else "-", f[3], [hex(v) for v in f[5:9]]))
    if not n: print(name, "no record found")
