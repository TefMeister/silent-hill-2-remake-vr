"""strxref.py <exe> <text> [--ascii] : find a whole UTF-16 (or ASCII) string in the exe and every rip-relative
lea / mov that points at it. Prints the string's address and each referencing instruction's address."""
import sys, struct, pefile
exe, text = sys.argv[1], sys.argv[2]
ascii_ = "--ascii" in sys.argv
pe = pefile.PE(exe, fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
data = open(exe, "rb").read()
def va_of(o):
    for s in pe.sections:
        if s.PointerToRawData <= o < s.PointerToRawData + s.SizeOfRawData: return BASE + s.VirtualAddress + o - s.PointerToRawData
needle = (text.encode("ascii") + b"\0") if ascii_ else (text.encode("utf-16-le") + b"\0\0")
lead = b"\0" if ascii_ else b"\0\0"
targets = []
at = 0
while True:
    at = data.find(needle, at)
    if at < 0: break
    if data[at - len(lead):at] == lead or not ascii_ and data[at - 2:at] != b"" and data[at - 1] == 0 and data[at - 2] == 0:
        v = va_of(at)
        if v: targets.append(v)
    at += 2
print("strings:", [hex(t) for t in targets])
tset = set(targets)
for s in pe.sections:
    if not (s.Characteristics & 0x20000000): continue
    raw = data[s.PointerToRawData:s.PointerToRawData + s.SizeOfRawData]
    sva = BASE + s.VirtualAddress
    lo, hi = min(tset) if tset else 0, max(tset) if tset else 0
    # every position: treat the 4 bytes as a disp32 ending an instruction
    import numpy as np
    a = np.frombuffer(raw, dtype=np.uint8)
    n = len(a) - 4
    d = (a[:n].astype(np.int64) | (a[1:n + 1].astype(np.int64) << 8) | (a[2:n + 2].astype(np.int64) << 16) | (a[3:n + 3].astype(np.int64) << 24))
    d = np.where(d >= 2**31, d - 2**32, d)
    tgt = sva + np.arange(n, dtype=np.int64) + 4 + d
    for t in targets:
        for i in np.nonzero(tgt == t)[0]:
            i = int(i)
            if i >= 3 and raw[i - 2] in (0x8D, 0x8B) and (raw[i - 1] & 0xC7) == 0x05:
                print("ref to %x at %x  (%s)" % (t, sva + i - 3, raw[i - 3:i + 4].hex()))
