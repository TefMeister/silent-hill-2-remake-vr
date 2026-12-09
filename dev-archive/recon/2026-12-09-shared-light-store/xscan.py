"""xscan.py <exe> str <text> [...]      : where a string sits (UTF-16 and ASCII), as virtual addresses
   xscan.py <exe> refs <va> [...]       : every rip-relative reference to those addresses in .text, decoded
   xscan.py <exe> dis <va> [count]      : a flat window of instructions
   xscan.py <exe> func <va>             : walk back to the function's start (a 0xCC run or the .pdata entry) and print it whole
   Reads the program file from disk only. Needs pefile, capstone, numpy."""
import sys, struct, bisect
import numpy as np, pefile, capstone

exe = sys.argv[1]
pe = pefile.PE(exe, fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
data = open(exe, "rb").read()
secs = [(s.Name.rstrip(b"\0").decode(), BASE + s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]
text = next(s for s in secs if s[0] == ".text")
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)


def off2va(off):
    for n, va, vs, ro, rs in secs:
        if ro <= off < ro + rs: return va + off - ro
    return None


def va2off(va):
    for n, va0, vs, ro, rs in secs:
        if va0 <= va < va0 + rs: return ro + va - va0
    return None


def pdata():
    for n, va, vs, ro, rs in secs:
        if n == ".pdata":
            a = np.frombuffer(data, dtype="<u4", count=rs // 12 * 3, offset=ro).reshape(-1, 3)
            return a[a[:, 0] != 0]
    return None


_PD = None
def func_bounds(va):
    global _PD
    if _PD is None: _PD = pdata()
    rva = va - BASE
    i = bisect.bisect_right(_PD[:, 0].tolist() if len(_PD) < 10 else _PD[:, 0], rva) - 1
    # chained unwind entries split one function into several ranges: walk back while the previous range touches this one
    lo, hi = int(_PD[i, 0]), int(_PD[i, 1])
    return BASE + lo, BASE + hi


def refs(targets):
    tset = np.array(sorted(targets), dtype=np.int64)
    n, va0, vs, ro, rs = text
    out = []
    for k in range(4):
        cnt = (rs - k) // 4
        a = np.frombuffer(data, dtype="<i4", count=cnt, offset=ro + k).astype(np.int64)
        tgt = a + (va0 + k + 4) + np.arange(cnt, dtype=np.int64) * 4
        for extra in (0, 1, 2, 4):   # an immediate after the displacement moves the end of the instruction
            hit = np.nonzero(np.isin(tgt + extra, tset))[0]
            for h in hit: out.append((va0 + k + int(h) * 4, int(tgt[h] + extra), extra))
    res = []
    for dva, t, extra in sorted(set(out)):
        o = va2off(dva)
        for back in range(1, 12):
            code = data[o - back:o - back + 16]
            ins = next(md.disasm(code, dva - back), None)
            if ins is None: continue
            if ins.size == back + 4 + extra and "rip" in ins.op_str:
                res.append((ins.address, t, "%s %s" % (ins.mnemonic, ins.op_str))); break
    return res


def dis(va, count=40, end=None):
    o = va2off(va)
    code = data[o:o + (end - va if end else count * 15)]
    k = 0
    for ins in md.disasm(code, va):
        tail = ""
        if "rip" in ins.op_str:
            try:
                d = int(ins.op_str.split("rip")[1].split("]")[0].replace(" ", ""), 16) if "0x" in ins.op_str.split("rip")[1].split("]")[0] else 0
                sign = -1 if "-" in ins.op_str.split("rip")[1].split("]")[0] else 1
                tail = "   ; -> 0x%X" % (ins.address + ins.size + sign * abs(d))
            except Exception: pass
        print("0x%X  %-8s %s%s" % (ins.address, ins.mnemonic, ins.op_str, tail))
        k += 1
        if end is None and k >= count: break


cmd = sys.argv[2]
if cmd == "str":
    for s in sys.argv[3:]:
        for enc, label in ((s.encode("utf-16-le"), "utf16"), (s.encode(), "ascii")):
            p = 0
            while True:
                p = data.find(enc, p)
                if p < 0: break
                print("%s  %s  0x%X" % (s, label, off2va(p) or 0)); p += 1
elif cmd == "refs":
    for a, t, s in refs([int(x, 16) for x in sys.argv[3:]]):
        lo, hi = func_bounds(a)
        print("0x%X  (in 0x%X..0x%X)  -> 0x%X   %s" % (a, lo, hi, t, s))
elif cmd == "dis":
    dis(int(sys.argv[3], 16), int(sys.argv[4]) if len(sys.argv) > 4 else 40)
elif cmd == "func":
    lo, hi = func_bounds(int(sys.argv[3], 16))
    print("; function 0x%X..0x%X (%d bytes)" % (lo, hi, hi - lo))
    dis(lo, end=hi)
