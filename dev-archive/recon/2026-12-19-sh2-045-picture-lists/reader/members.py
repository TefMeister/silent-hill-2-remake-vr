"""members.py <exe> <lo-hex> <hi-hex> : list shader-parameter member thunks in a range
(lea rax,[name]; ... mov dword [rsp+0x30], line; mov dword [rsp+0x34], offset; mov word [rsp+0x38], basetype).
Prints thunk address, name, type, line, struct offset, base type."""
import sys, re, subprocess, os
sys.argv = [sys.argv[0], sys.argv[1], sys.argv[2]] + sys.argv[3:]
import importlib.util
here = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("fnmod", os.path.join(here, "fn.py"))
exe, lo, hi = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
sys.argv = [sys.argv[0], exe, hex(lo)]
fn = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fn)
import capstone
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
md.detail = True
v = lo
while v < hi:
    c = fn.chunk_of(v)
    if not c:
        v += 0x10
        continue
    names = []
    line = off = bt = None
    for ins in md.disasm(fn.read(c[0], c[1] - c[0]), c[0]):
        if ins.mnemonic == "lea" and "rip" in ins.op_str:
            t = ins.address + ins.size + ins.operands[1].mem.disp
            s = fn.strat(t)
            if s:
                names.append(s)
        m = re.match(r"dword ptr \[rsp \+ 0x(3[04])\], (0x[0-9a-f]+|\d+)$", ins.op_str)
        if ins.mnemonic == "mov" and m:
            if m.group(1) == "30":
                line = int(m.group(2), 0)
            else:
                off = int(m.group(2), 0)
        m = re.match(r"word ptr \[rsp \+ 0x38\], (0x[0-9a-f]+|\d+)$", ins.op_str)
        if ins.mnemonic == "mov" and m:
            bt = int(m.group(1), 0)
    if names:
        print("%x  %-45s line=%s off=%s bt=%s" % (c[0], " ".join(names), line, hex(off) if off is not None else None, bt))
    v = c[1]
