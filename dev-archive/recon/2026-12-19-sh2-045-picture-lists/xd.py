"""dis.py <exe> <va-hex> <count> : disassemble <count> instructions at a virtual address, from the file on disk"""
import sys, pefile, capstone
exe, va, n = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
pe = pefile.PE(exe, fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
data = open(exe, "rb").read()
def off(v):
    r = v - BASE
    for s in pe.sections:
        if s.VirtualAddress <= r < s.VirtualAddress + s.Misc_VirtualSize: return s.PointerToRawData + r - s.VirtualAddress
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
o = off(va)
for i, ins in enumerate(md.disasm(data[o:o + n * 15], va)):
    if i >= n: break
    print("%x: %-24s %s %s" % (ins.address, ins.bytes.hex(), ins.mnemonic, ins.op_str))
