"""strfind.py <exe> <text> [--ascii] : every UTF-16 (or ASCII) string in the exe that CONTAINS <text>, with the
whole string and every rip-relative lea / mov that points at its start. (strxref.py beside the 2026-12-19 recon wants
the whole string; this one is for when only a part is known.)"""
import sys, struct, pefile

exe, text = sys.argv[1], sys.argv[2]
ascii_ = "--ascii" in sys.argv
pe = pefile.PE(exe, fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
data = open(exe, "rb").read()
step = 1 if ascii_ else 2


def va_of(o):
    for s in pe.sections:
        if s.PointerToRawData <= o < s.PointerToRawData + s.SizeOfRawData:
            return BASE + s.VirtualAddress + o - s.PointerToRawData
    return None


needle = text.encode("ascii") if ascii_ else text.encode("utf-16-le")
found = {}
at = 0
while True:
    at = data.find(needle, at)
    if at < 0:
        break
    start = at
    while start >= step and (data[start - step] >= 0x20 and data[start - step] < 0x7F) and (ascii_ or data[start - 1] == 0):
        start -= step
    end = at
    while data[end] != 0 or (not ascii_ and data[end + 1] != 0):
        end += step
    v = va_of(start)
    if v:
        raw = data[start:end]
        found[v] = raw.decode("ascii" if ascii_ else "utf-16-le", "replace")
    at = end + step
for v, s in sorted(found.items()):
    print(f"{v:x}  {s!r}")
targets = set(found)
for s in pe.sections:
    if not (s.Characteristics & 0x20000000):
        continue
    sec = data[s.PointerToRawData:s.PointerToRawData + s.SizeOfRawData]
    sva = BASE + s.VirtualAddress
    i = 0
    while True:
        i = sec.find(b"\x8d", i)
        if i < 0:
            break
        if i >= 1 and i + 6 <= len(sec) and (sec[i + 1] & 0xC7) == 0x05 and (sec[i - 1] & 0xF8) == 0x48:
            rel = struct.unpack_from("<i", sec, i + 2)[0]
            t = sva + i + 6 + rel
            if t in targets:
                print(f"  ref {sva + i - 1:x} -> {t:x} {found[t]!r}")
        i += 1
