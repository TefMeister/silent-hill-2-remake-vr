"""callers.py <exe> <va> [...] : every direct call/jmp (E8/E9 rel32) in .text to each address, with the .pdata function holding it."""
import sys, bisect
import numpy as np, pefile
exe = sys.argv[1]
pe = pefile.PE(exe, fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
data = open(exe, "rb").read()
secs = [(s.Name.rstrip(b"\0").decode(), BASE + s.VirtualAddress, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]
n, tva, tro, trs = next(s for s in secs if s[0] == ".text")
pn, pva, pro, prs = next(s for s in secs if s[0] == ".pdata")
pd = np.frombuffer(data, dtype="<u4", count=prs // 12 * 3, offset=pro).reshape(-1, 3)
pd = pd[pd[:, 0] != 0]
starts = pd[:, 0].astype(np.int64) + BASE
buf = np.frombuffer(data, dtype=np.uint8, count=trs, offset=tro)
for t in sys.argv[2:]:
    target = int(t, 16)
    print("target 0x%X" % target)
    for op in (0xE8, 0xE9):
        idx = np.nonzero(buf[:-5] == op)[0]
        rel = (buf[idx + 1].astype(np.int64) | (buf[idx + 2].astype(np.int64) << 8) | (buf[idx + 3].astype(np.int64) << 16) | (buf[idx + 4].astype(np.int64) << 24))
        rel = np.where(rel >= 2**31, rel - 2**32, rel)
        dest = tva + idx + 5 + rel
        for i in idx[dest == target]:
            va = tva + int(i)
            k = bisect.bisect_right(starts, va) - 1
            print("  %s at 0x%X  in function chunk 0x%X..0x%X" % ("call" if op == 0xE8 else "jmp ", va, starts[k], BASE + int(pd[k, 1])))
