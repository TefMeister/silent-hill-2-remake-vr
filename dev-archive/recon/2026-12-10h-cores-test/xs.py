"""xs.py: small static helpers over the game's program file (no game running).
  xs.py str <text>            : RVAs of a UTF-16 string, then code that points at each (lea/mov rip-relative)
  xs.py xref <rva-hex> ...    : code that points at an RVA (rip-relative disp32, any instruction) + call/jmp rel32
  xs.py dis <rva-hex> [n]     : n instructions from an RVA
  xs.py fn <rva-hex>          : the .pdata function holding an RVA
  xs.py glob <rva-hex>        : every instruction touching a global, with read/write guess
"""
import sys, struct, mmap, bisect
import pefile, capstone

EXE = r"C:\Steam\steamapps\common\SILENT HILL 2\SHProto\Binaries\Win64\SHProto-Win64-Shipping.exe"
pe = pefile.PE(EXE, fast_load=True)
f = open(EXE, "rb"); mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
SECS = [(s.Name.rstrip(b"\0").decode(), s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64); md.detail = False

def off2rva(o):
    for n, va, vs, po, ps in SECS:
        if po <= o < po + ps: return va + o - po
def rva2off(r):
    for n, va, vs, po, ps in SECS:
        if va <= r < va + max(vs, ps): return po + r - va
def text():
    for n, va, vs, po, ps in SECS:
        if n == ".text": return va, po, min(vs, ps)

_pd = None
def pdata():
    global _pd
    if _pd is None:
        for n, va, vs, po, ps in SECS:
            if n == ".pdata":
                raw = mm[po:po + min(vs, ps)]
                _pd = [struct.unpack_from("<III", raw, i) for i in range(0, len(raw) - 11, 12)]
                _pd = [e for e in _pd if e[0]]
    return _pd
def fn(r):
    p = pdata(); i = bisect.bisect_right([e[0] for e in p], r) - 1 if False else None
    starts = fn.starts if hasattr(fn, "starts") else None
    if starts is None:
        starts = fn.starts = [e[0] for e in p]
    i = bisect.bisect_right(starts, r) - 1
    if i >= 0 and p[i][0] <= r < p[i][1]: return p[i]
    return None

def xrefs(targets):
    """scan .text for any 4-byte disp that resolves rip-relative to a target (assumes disp is the last 4 bytes
    of the instruction, or followed by 1 or 4 immediate bytes)."""
    tva, tpo, tsz = text()
    tset = set(targets); out = []
    lo, hi = min(tset), max(tset)
    import numpy as np
    buf = np.frombuffer(mm, dtype=np.uint8, count=tsz, offset=tpo)
    # every byte position as int32 disp
    for trail in (0, 1, 4):
        d = np.lib.stride_tricks.sliding_window_view(buf, 4)[: tsz - 8].view("<i4").reshape(-1)
        pos = np.arange(d.shape[0], dtype=np.int64)
        tgt = tva + pos + 4 + trail + d
        m = (tgt >= lo) & (tgt <= hi)
        for p in pos[m]:
            t = int(tgt[p])
            if t in tset: out.append((tva + int(p), trail, t))
    return sorted(set(out))

def dis(r, n=30, stop_ret=False):
    o = rva2off(r); code = mm[o:o + n * 15]
    k = 0
    for ins in md.disasm(code, r):
        print(f"  {ins.address:08x}  {ins.mnemonic} {ins.op_str}")
        k += 1
        if k >= n or (stop_ret and ins.mnemonic in ("ret", "int3")): break

def insn_at_disp(pos, trail):
    """find the instruction that holds a disp at rva pos by decoding from the function start"""
    e = fn(pos)
    if not e: return None
    o = rva2off(e[0]); code = mm[o:o + (e[1] - e[0])]
    for ins in md.disasm(code, e[0]):
        if ins.address <= pos < ins.address + ins.size: return ins
        if ins.address > pos: break
    return None

if __name__ == "__main__":
    c = sys.argv[1]
    if c == "str":
        s = sys.argv[2].encode("utf-16-le")
        i = 0; hits = []
        while True:
            i = mm.find(s, i)
            if i < 0: break
            hits.append(off2rva(i)); i += 2
        print("string at", [hex(h) for h in hits if h])
        for p, tr, t in xrefs([h for h in hits if h]):
            ins = insn_at_disp(p, tr); e = fn(p)
            print(f"  {p:08x} -> {t:08x} fn {e[0]:08x}-{e[1]:08x}" if e else f"  {p:08x} -> {t:08x}", "|", (ins.mnemonic + " " + ins.op_str) if ins else "?")
    elif c == "xref" or c == "glob":
        ts = [int(a, 16) for a in sys.argv[2:]]
        for p, tr, t in xrefs(ts):
            ins = insn_at_disp(p, tr); e = fn(p)
            if ins is None: continue
            print(f"  {ins.address:08x} -> {t:08x} fn {e[0]:08x}-{e[1]:08x} | {ins.mnemonic} {ins.op_str}")
    elif c == "dis":
        dis(int(sys.argv[2], 16), int(sys.argv[3]) if len(sys.argv) > 3 else 40)
    elif c == "fn":
        e = fn(int(sys.argv[2], 16)); print([hex(x) for x in e] if e else None)
