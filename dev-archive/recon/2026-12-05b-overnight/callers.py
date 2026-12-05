"""Offline: for each UTF-16 class name, find the code that lea's it (its GetPrivateStaticClass / StaticClass), then
every direct call (E8) or jump (E9) to that function, and the function each caller sits in (start found by the CC
padding before it). Prints VAs; this exe only."""
import re, struct, sys
import pefile

EXE = sys.argv[1]
names = sys.argv[2:]
pe = pefile.PE(EXE, fast_load=True)
base = pe.OPTIONAL_HEADER.ImageBase
data = pe.__data__
text = [s for s in pe.sections if s.Name.startswith(b".text")][0]
t_off, t_va = text.PointerToRawData, base + text.VirtualAddress
tb = data[t_off:t_off + text.SizeOfRawData]

def va_of(off):
    for s in pe.sections:
        if s.PointerToRawData <= off < s.PointerToRawData + s.SizeOfRawData:
            return base + s.VirtualAddress + (off - s.PointerToRawData)

def func_start(tpos):
    # walk back to the previous run of >=2 int3 (CC) bytes, aligned start after it
    p = tpos
    while p > 2:
        if tb[p - 1] == 0xCC and tb[p - 2] == 0xCC:
            return p
        p -= 1
    return 0

def rip_refs(target_va):
    """positions in .text of `lea r64, [rip+disp]` (48/4C 8D modrm 05/0D/15/1D/25/2D/35/3D) to target"""
    out = []
    for m in re.finditer(rb'[\x48\x4C]\x8D[\x05\x0D\x15\x1D\x25\x2D\x35\x3D]', tb):
        p = m.start()
        disp = struct.unpack_from("<i", tb, p + 3)[0]
        if t_va + p + 7 + disp == target_va:
            out.append(p)
    return out

def calls_to(fn_va):
    out = []
    for m in re.finditer(rb'[\xE8\xE9]', tb):
        p = m.start()
        if p + 5 > len(tb): break
        rel = struct.unpack_from("<i", tb, p + 1)[0]
        if t_va + p + 5 + rel == fn_va:
            out.append(p)
    return out

for n in names:
    needle = (n + "\0").encode("utf-16le")
    for m in re.finditer(re.escape(needle), data):
        if m.start() % 2: continue
        sva = va_of(m.start())
        refs = rip_refs(sva)
        print(f"== {n} utf16 at 0x{sva:X}: {len(refs)} lea refs")
        for r in refs:
            fs = func_start(r)
            fva = t_va + fs
            cs = calls_to(fva)
            print(f"   lea at 0x{t_va + r:X} in fn 0x{fva:X}; {len(cs)} direct calls/jumps to it")
            for c in cs[:40]:
                cf = t_va + func_start(c)
                kind = "call" if tb[c] == 0xE8 else "jmp"
                print(f"      {kind} at 0x{t_va + c:X} in fn 0x{cf:X}")
