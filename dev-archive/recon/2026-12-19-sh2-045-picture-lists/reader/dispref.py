"""dispref.py <exe> <disp-hex> [--lea] [--max N] : every instruction in executable sections whose memory operand has
displacement <disp> (non-rip base). Prints the instruction and its containing function (.pdata chunk start)."""
import sys, os, struct, importlib.util
import numpy as np
import capstone
here = os.path.dirname(os.path.abspath(__file__))
exe, disp = sys.argv[1], int(sys.argv[2], 16)
only_lea = "--lea" in sys.argv
mx = int(sys.argv[sys.argv.index("--max") + 1]) if "--max" in sys.argv else 100000
sys.argv = [sys.argv[0], exe, "0"]
spec = importlib.util.spec_from_file_location("fnmod", os.path.join(here, "fn.py"))
fn = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fn)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
md.detail = True
pat = struct.pack("<I", disp)
count = 0
for s in fn.pe.sections:
    if not (s.Characteristics & 0x20000000):
        continue
    raw = fn.data[s.PointerToRawData:s.PointerToRawData + s.SizeOfRawData]
    sva = fn.BASE + s.VirtualAddress
    at = 0
    while True:
        at = raw.find(pat, at)
        if at < 0 or count >= mx:
            break
        found = None
        for back in range(2, 9):
            st = at - back
            for ins in md.disasm(raw[st:st + 16], sva + st):
                if ins.address + ins.size > sva + at + 3 and ins.address <= sva + at:
                    for op in ins.operands:
                        if op.type == capstone.x86.X86_OP_MEM and op.mem.disp == disp and op.mem.base not in (0, capstone.x86.X86_REG_RIP):
                            found = ins
                break
            if found:
                break
        if found and (not only_lea or found.mnemonic == "lea"):
            c = fn.chunk_of(found.address)
            print("%x %-6s %-40s fn=%s" % (found.address, found.mnemonic, found.op_str, hex(fn.primary(c)[0]) if c else "?"))
            count += 1
        at += 1
