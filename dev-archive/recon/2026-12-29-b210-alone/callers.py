"""callers.py <rva hex> ... : every direct call or jump to these functions in the game's exe, and whether the answer (rax) is tested for
nothing within the next instructions. File only, no game. [ID SH2-145, SH2-079]"""
import sys, capstone, pefile, numpy as np
pe = pefile.PE(r"C:\Steam\steamapps\common\SILENT HILL 2\SHProto\Binaries\Win64\SHProto-Win64-Shipping.exe", fast_load=True)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
t = pe.sections[0]; b = np.frombuffer(t.get_data(), np.uint8); va = t.VirtualAddress
at = np.flatnonzero((b[:-5] == 0xE8) | (b[:-5] == 0xE9))
rel = (b[at + 1].astype(np.int64) | b[at + 2].astype(np.int64) << 8 | b[at + 3].astype(np.int64) << 16 | b[at + 4].astype(np.int64) << 24)
rel = np.where(rel >= 1 << 31, rel - (1 << 32), rel); to = at + va + 5 + rel
for a in sys.argv[1:]:
    f = int(a, 16); hits = at[to == f]; print("=== %x: %d calls" % (f, len(hits)))
    for h in hits[:60]:
        r = int(h) + va; ins = list(md.disasm(bytes(b[h + 5:h + 5 + 60]), r + 5))[:7]
        s = "; ".join("%s %s" % (i.mnemonic, i.op_str) for i in ins)
        print("%x %s %s | %s" % (r, "JMP " if b[h] == 0xE9 else "call", "tested    " if any(x in s.split("; ")[k] for x in ("test rax, rax",) for k in range(min(5, len(ins)))) else "NOT TESTED", s[:230]))
