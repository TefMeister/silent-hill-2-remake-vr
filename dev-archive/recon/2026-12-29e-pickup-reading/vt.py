"""vt.py <exe> <function-rva> [...]: which virtual tables hold a function (the table's slot number is counted back to the first code pointer)."""
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
x = Exe(sys.argv[1]); d = x.data; tx = [s for s in x.secs if s[5]][0]
iscode = lambda q: x.base + tx[1] <= q < x.base + tx[1] + tx[2]
for a in sys.argv[2:]:
    p = struct.pack("<Q", x.base + int(a, 16)); j = -1; n = 0
    while n < 12:
        j = d.find(p, j + 1)
        if j < 0: break
        if j % 8: continue
        s = j
        while iscode(struct.unpack_from("<Q", d, s - 8)[0]): s -= 8
        print("%s in table exe+%X slot +%X (entry exe+%X)" % (a, x.off2rva(s), j - s, x.off2rva(j))); n += 1
