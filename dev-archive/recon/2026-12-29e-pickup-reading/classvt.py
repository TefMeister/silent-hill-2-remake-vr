"""classvt.py <exe> <ClassName with its U/A letter> [...]: from a class name to its size, its constructor and its virtual tables.
Route: the name text -> the class's registration function -> the constructor it hands over -> the table addresses written there."""
import sys, os, struct, re
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "exexref"))
from exexref import Exe
import capstone, numpy as np
x = Exe(sys.argv[1]); d = x.data
tx = [s for s in x.secs if s[5]][0]; T = np.frombuffer(d, dtype=np.uint8, count=tx[4], offset=tx[3])
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
# every "lea r64,[rip+x]" in the code, once
i = np.nonzero(((T[:-7] == 0x48) | (T[:-7] == 0x4c)) & (T[1:-6] == 0x8d) & ((T[2:-5] & 0xc7) == 0x05))[0]
disp = (T[i + 3].astype(np.int64) | T[i + 4].astype(np.int64) << 8 | T[i + 5].astype(np.int64) << 16 | T[i + 6].astype(np.int64) << 24)
disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp); at = i + tx[1]; tgt = at + 7 + disp
def ins(rva, n):
    out = []
    for k in md.disasm(x.read(rva, n * 8 + 16), rva):
        out.append((k.address, k.mnemonic, k.op_str, k.size))
        if len(out) >= n or k.mnemonic == "int3": break
    return out
def riplea(k):
    m = re.match(r"(\w+), \[rip ([+-]) (0x[0-9a-f]+|\d+)\]", k[2])
    return (m.group(1), k[0] + k[3] + (1 if m.group(2) == "+" else -1) * int(m.group(3), 0)) if k[1] == "lea" and m else None
def ctor(rva, depth=0):
    """follow a thunk to the constructor, list table writes [reg+off]"""
    L = ins(rva, 400); reg = {}; vt = []; calls = []
    for k in L:
        r = riplea(k)
        if r: reg[r[0]] = r[1]; continue
        m = re.match(r"(\w+), ", k[2])
        if m and k[1] not in ("cmp", "test"): reg.pop(m.group(1), None)
        m = re.match(r"qword ptr \[(\w+)(?: \+ (0x[0-9a-f]+|\d+))?\], (\w+)$", k[2])
        if k[1] == "mov" and m and m.group(3) in reg and reg[m.group(3)] > 0x5E00000: vt.append((int(m.group(2) or "0", 0), reg[m.group(3)]))
        if (k[1] in ("call", "jmp") or k[1] == "jne" and depth) and k[2].startswith("0x"): calls.append(int(k[2], 16))
        if k[1] == "int3" or k[1] == "ret" and not depth: break
    return vt, calls
for name in sys.argv[2:]:
    w = ("\0" + name + "\0").encode("utf-16le"); o = d.find(w)
    if o < 0: print(name, "name text not found"); continue
    s = x.off2rva(o + 2); hit = at[(tgt == s + 2)]
    if not len(hit): print(name, "nobody points at the name"); continue
    for h in hit:
        L = ins(int(h) - 90, 1); k0 = None
        # decode from the function's start through the call
        f = int(h)
        for back in range(0, 140):
            if x.read(f - back - 1, 1) == b"\xcc": f = f - back; break
        L = ins(f, 60); regs = {}; stk = {}; size = None
        for k in L:
            r = riplea(k)
            if r: regs[r[0]] = r[1]; continue
            m = re.match(r"qword ptr \[(r11 - |rsp \+ )(0x[0-9a-f]+)\], (\w+)$", k[2])
            if k[1] == "mov" and m and m.group(3) in regs: stk[m.group(1)[:3] + m.group(2)] = regs[m.group(3)]
            m = re.match(r"dword ptr \[rsp \+ 0x20\], (0x[0-9a-f]+)$", k[2])
            if m: size = int(m.group(1), 16)
        c = stk.get("r110x30") or stk.get("rsp0x48"); print("%s: registration exe+%X, size %s, constructor thunk %s" % (name, f, hex(size) if size else "?", hex(c) if c else stk))
        if not c: continue
        seen = 0; cur = c
        while seen < 3:
            vt, calls = ctor(cur, seen == 0)
            if vt: print("   at exe+%X tables:" % cur, " ".join("+%X=%X" % v for v in vt[-6:])); break
            if not calls: print("   no table write at exe+%X" % cur); break
            cur = calls[-1]; seen += 1
