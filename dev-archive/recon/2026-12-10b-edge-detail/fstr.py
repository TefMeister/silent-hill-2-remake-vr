"""fstr.py <exe> <va> [span] : strings (UTF-16 or ASCII) referenced rip-relative from the function holding <va>, plus
neighbouring chunks within +/- span bytes (default 0x1800), to name a function by its texts."""
import sys, re
import pefile, capstone
exe = sys.argv[1]; va0 = int(sys.argv[2], 16); span = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x1800
pe = pefile.PE(exe, fast_load=True); B = pe.OPTIONAL_HEADER.ImageBase
data = open(exe, "rb").read()
secs = [(B + s.VirtualAddress, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]
def off(va):
    for v, r, n in secs:
        if v <= va < v + n: return r + va - v
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64); md.detail = True
lo = va0 - span; hi = va0 + span
code = data[off(lo):off(hi)]
seen = set()
pos = 0
while pos < len(code):
    got = False
    for ins in md.disasm(code[pos:], lo + pos):
        got = True
        pos = ins.address - lo + ins.size
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_RIP:
                t = ins.address + ins.size + op.mem.disp
                o = off(t)
                if o is None or t in seen: continue
                seen.add(t)
                m = re.match(rb"(?:[\x20-\x7e]\x00){4,}", data[o:o + 400])
                if m: print("0x%X  W %s" % (ins.address, m.group().decode("utf-16-le")))
                else:
                    m = re.match(rb"[\x20-\x7e]{5,}", data[o:o + 200])
                    if m and b"\x00" == data[o + len(m.group()):o + len(m.group()) + 1]: print("0x%X  A %s" % (ins.address, m.group().decode()))
    if not got: pos += 1
    else: pos += 0
    if pos >= len(code): break
    # resync after an undecodable byte
    if not got: continue
    pos += 1
