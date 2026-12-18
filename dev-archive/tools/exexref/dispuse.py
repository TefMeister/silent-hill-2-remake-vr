"""dispuse.py: which code touches a struct field at a given offset, in a range of the exe.

    python dispuse.py <exe> <from-rva-hex> <to-rva-hex> <offset-hex> [<offset-hex> ...]

Byte-searches the range for the 4-byte displacement, disassembles each hit's function (from the unwind table) and
prints the instructions that really use [reg + offset], with W (written) or R (read). Nothing is run.
"""
import sys, struct
import capstone
from exexref import Exe


def main():
    path, lo, hi = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
    offs = [int(a, 16) for a in sys.argv[4:]]
    x = Exe(path)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    blob = x.read(lo, hi - lo)
    funcs = {}
    for off in offs:
        pat = struct.pack("<I", off)
        k = 0
        while True:
            k = blob.find(pat, k)
            if k < 0:
                break
            f = x.func(lo + k)
            if f:
                funcs.setdefault(f, set()).add(off)
            k += 1
    for (b, e) in sorted(funcs):
        code = x.read(b, e - b)
        lines = []
        for ins in md.disasm(code, b):
            for i, op in enumerate(ins.operands):
                if op.type == capstone.x86.X86_OP_MEM and op.mem.disp in offs and op.mem.base != 0 and \
                        ins.reg_name(op.mem.base) not in ("rsp", "rbp", "rip"):
                    rw = "W" if (i == 0 and ins.mnemonic.startswith(("mov", "and", "or", "add", "sub", "xor", "inc", "dec", "set"))) else "R"
                    if ins.mnemonic == "lea":
                        rw = "&"
                    lines.append("   %s %08x  %-8s %s" % (rw, ins.address, ins.mnemonic, ins.op_str))
        if lines:
            print("func %08x-%08x" % (b, e))
            print("\n".join(lines))


if __name__ == "__main__":
    main()
