"""natives.py <exe> <Class> [...]: the native functions a class registers (name -> exec stub -> address), by the name table."""
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
x = Exe(sys.argv[1]); d = x.data
tx = [s for s in x.secs if s[5]][0]
def text(p):
    o = x.rva2off(p - x.base) if 0 < p - x.base < 0x10000000 else None
    if not o: return None
    s = d[o:o + 80].split(b"\0")[0]
    return s.decode() if len(s) > 2 and all(32 <= c < 127 for c in s) else None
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
            f = struct.unpack_from("<Q", d, j + 8)[0] - x.base
            if tx[1] <= f < tx[1] + tx[2]:
                # walk the table both ways
                a = j
                while True:
                    n, g = struct.unpack_from("<QQ", d, a - 16)
                    if text(n) and tx[1] <= g - x.base < tx[1] + tx[2]: a -= 16
                    else: break
                print("table at exe+%X:" % x.off2rva(a))
                while True:
                    n, g = struct.unpack_from("<QQ", d, a)
                    if not (text(n) and tx[1] <= g - x.base < tx[1] + tx[2]): break
                    print("   %-34s exe+%X" % (text(n), g - x.base)); a += 16
