"""strxref.py <exe> list <substring>      every UTF-16 (and ASCII) string holding the substring, with its address
   strxref.py <exe> refs <exact string>   every rip-relative reference in the code to that exact UTF-16 string
Reads the program file on disk only."""
import re, sys, struct
import pefile

exe, mode, what = sys.argv[1], sys.argv[2], sys.argv[3]
pe = pefile.PE(exe, fast_load=True)
base = pe.OPTIONAL_HEADER.ImageBase
data = open(exe, "rb").read()
secs = [(s.Name.rstrip(b"\0").decode(), s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]

def off2rva(o):
    for n, va, vs, po, ps in secs:
        if po <= o < po + ps: return va + o - po
    return None

def find_all(b):
    out, i = [], data.find(b)
    while i != -1:
        out.append(i); i = data.find(b, i + 1)
    return out

if mode == "list":
    seen = set()
    for enc, step in (("utf-16-le", 2), ("ascii", 1)):
        for o in find_all(what.encode(enc)):
            # walk back to the string's start, forward to its end
            s = o
            while s - step >= 0 and 32 <= data[s - step] < 127 and (step == 1 or data[s - step + 1] == 0): s -= step
            e = o
            while 32 <= data[e] < 127 and (step == 1 or data[e + 1] == 0): e += step
            t = data[s:e].decode(enc, "replace")
            if (t, enc) in seen: continue
            seen.add((t, enc))
            r = off2rva(s)
            print(f"{enc[:5]} +0x{r:X}  {t[:200]}" if r is not None else f"{enc[:5]} (file {s:X}) {t[:200]}")
else:
    targets = []
    for o in find_all(what.encode("utf-16-le") + b"\0\0"):
        if o >= 2 and data[o - 2:o] != b"\0\0" and 32 <= data[o - 2] < 127: continue   # inside a longer string
        r = off2rva(o)
        if r is not None: targets.append(r)
    print("string at:", [f"+0x{t:X}" for t in targets])
    tset = set(targets)
    for n, va, vs, po, ps in secs:
        if n not in (".text",): continue
        blob = data[po:po + ps]
        # any 4-byte displacement d at position p with va+p+4+d == target (covers lea/mov/cmp rip-relative forms)
        import numpy as np
        arr = np.frombuffer(blob, np.uint8)
        for t in tset:
            # candidates: positions where the int32 equals t - (va + p + 4)
            n4 = len(blob) - 4
            v = (arr[0:n4].astype(np.int64) | (arr[1:n4 + 1].astype(np.int64) << 8) | (arr[2:n4 + 2].astype(np.int64) << 16) | (arr[3:n4 + 3].astype(np.int64) << 24))
            v = np.where(v >= 2**31, v - 2**32, v)
            p = np.arange(n4, dtype=np.int64)
            hits = np.nonzero(v == t - (va + p + 4))[0]
            for h in hits:
                print(f"  ref at +0x{va + int(h) - 3:X} (bytes {blob[h-3:h+4].hex()}) -> +0x{t:X}")
