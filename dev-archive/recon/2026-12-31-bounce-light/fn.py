"""fn.py <va-hex> [--calls] [--out file] : disassemble the whole function chunk that holds <va> (found through .pdata).
Rip-relative operands that point at text are annotated with the text; direct calls are annotated with a known name (KNOWN below).
--calls prints only the lines that carry text or a call: the function's outline."""
import sys

import capstone

import pe

KNOWN = {
    0x141071CA0: "MAKE PICTURE (FRDGBuilder::CreateTexture)",
    0x1440290C0: "WIPE WHOLE PICTURE (the engine's clear, builder, picture, colour)",
}
try:
    for line in open(__file__.replace("fn.py", "known.txt")):
        p = line.split(None, 1)
        if len(p) == 2 and not line.startswith("#"):
            KNOWN[int(p[0], 16)] = p[1].strip()
except OSError:
    pass


def dump(va, calls_only=False, out=sys.stdout):
    c = pe.chunk_of(va)
    if c is None:
        print("no function table entry for %x" % va, file=out)
        return
    # a large function is cut into several table entries chained to the first: take them all, in address order
    start = pe.primary(va)
    lo, hi = start, pe.chunk_of(start)[1]
    while True:
        n = pe.chunk_of(hi)
        if n is None or pe.primary(hi) != start:
            break
        hi = n[1]
    print("function %x-%x (asked: %x)" % (lo, hi, va), file=out)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    for ins in md.disasm(pe.read(lo, hi - lo), lo):
        note = ""
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_RIP:
                t = ins.address + ins.size + op.mem.disp
                s = pe.strat(t)
                note = " ; [%x]%s" % (t, (" " + s) if s else "")
        is_call = ins.mnemonic == "call"
        if ins.mnemonic in ("call", "jmp") and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            t = ins.operands[0].imm
            if t in KNOWN:
                note = " ; " + KNOWN[t]
            elif is_call:
                note = " ; fn"
        if calls_only and not (is_call or '"' in note):
            continue
        print("%x: %-22s %s %s%s" % (ins.address, ins.bytes.hex()[:22], ins.mnemonic, ins.op_str, note), file=out)


if __name__ == "__main__":
    va = int(sys.argv[1], 16)
    o = sys.stdout
    if "--out" in sys.argv:
        o = open(sys.argv[sys.argv.index("--out") + 1], "w")
    dump(va, "--calls" in sys.argv, o)
