"""disp.py <exe> <disp-hex> [lo-va hi-va] : every instruction in .text whose memory operand has that 32-bit displacement
   (a field offset in a big structure), decoded, with the function it sits in. Reads the file from disk only."""
import sys, struct, bisect
import numpy as np, pefile, capstone

exe, disp = sys.argv[1], int(sys.argv[2], 16)
lo = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0
hi = int(sys.argv[4], 16) if len(sys.argv) > 4 else 1 << 62
pe = pefile.PE(exe, fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
data = open(exe, "rb").read()
t = next(s for s in pe.sections if s.Name.startswith(b".text"))
pd = next(s for s in pe.sections if s.Name.startswith(b".pdata"))
P = np.frombuffer(data, dtype="<u4", count=pd.SizeOfRawData // 12 * 3, offset=pd.PointerToRawData).reshape(-1, 3)
P = P[P[:, 0] != 0]
starts = P[:, 0].astype(np.int64)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
ro, va0 = t.PointerToRawData, BASE + t.VirtualAddress
needle = struct.pack("<I", disp)
p = ro
want = "0x%x]" % disp
while True:
    p = data.find(needle, p, ro + t.SizeOfRawData)
    if p < 0: break
    va = va0 + p - ro
    if lo <= va < hi:
        for back in range(2, 9):
            ins = next(md.disasm(data[p - back:p - back + 16], va - back), None)
            if ins is not None and ins.size >= back + 4 and want in ins.op_str and "rip" not in ins.op_str and "rsp" not in ins.op_str and "rbp" not in ins.op_str:
                i = bisect.bisect_right(starts, ins.address - BASE) - 1
                print("0x%X  (fn 0x%X)  %s %s" % (ins.address, BASE + int(P[i, 0]), ins.mnemonic, ins.op_str)); break
    p += 1
