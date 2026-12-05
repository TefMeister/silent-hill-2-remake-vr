"""Given seed UFunction names, find their {char* name, exec} pair table in .rdata/.data and print every entry of that
table (all native UFunctions of the same class). Offline, the exe on disk only."""
import re, struct, sys
import pefile

EXE = sys.argv[1]
seeds = sys.argv[2:]
pe = pefile.PE(EXE, fast_load=True)
base = pe.OPTIONAL_HEADER.ImageBase
data = pe.__data__
text = [s for s in pe.sections if s.Name.startswith(b".text")][0]
tlo, thi = base + text.VirtualAddress, base + text.VirtualAddress + text.Misc_VirtualSize

def va_of(off):
    for s in pe.sections:
        if s.PointerToRawData <= off < s.PointerToRawData + s.SizeOfRawData:
            return base + s.VirtualAddress + (off - s.PointerToRawData)
def off_of(va):
    rva = va - base
    for s in pe.sections:
        if s.VirtualAddress <= rva < s.VirtualAddress + max(s.SizeOfRawData, 1):
            return s.PointerToRawData + (rva - s.VirtualAddress)
def cstr(va):
    o = off_of(va)
    if o is None: return None
    e = data.find(b"\0", o, o + 200)
    if e < 0: return None
    s = data[o:e]
    if not re.fullmatch(rb"[A-Za-z_][A-Za-z0-9_]*", s or b"-"): return None
    return s.decode()
def q(o): return struct.unpack_from("<Q", data, o)[0]

done = set()
for n in seeds:
    for m in re.finditer(b"\0" + re.escape(n.encode() + b"\0"), data):
        sva = va_of(m.start() + 1)
        if sva is None: continue
        needle = struct.pack("<Q", sva)
        for pm in re.finditer(re.escape(needle), data):
            o = pm.start()
            if o % 8: continue
            if not (tlo <= q(o + 8) < thi): continue
            # walk to the table start
            s = o
            while cstr(q(s - 16)) and tlo <= q(s - 8) < thi: s -= 16
            if s in done: continue
            done.add(s)
            print(f"== table at 0x{va_of(s):X} (seed {n})")
            e = s
            while cstr(q(e)) and tlo <= q(e + 8) < thi:
                print(f"  {cstr(q(e)):50s} exec 0x{q(e+8):X}")
                e += 16
