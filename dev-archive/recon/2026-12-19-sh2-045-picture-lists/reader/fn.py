"""fn.py <exe> <va-hex> [maxlen] : find the function containing <va> through .pdata, disassemble all of it,
annotate rip-relative targets that hold a UTF-16 or ASCII string, and call targets.
Cache of the PE kept in a pickle beside this script for speed."""
import sys, os, struct, bisect, pefile, capstone

EXE = sys.argv[1]
VA = int(sys.argv[2], 16)
MAXLEN = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x4000

pe = pefile.PE(EXE, fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
data = open(EXE, "rb").read()
secs = [(BASE + s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]


def off(v):
    for va, vs, pr, rs in secs:
        if va <= v < va + vs:
            r = v - va
            return pr + r if r < rs else None
    return None


def read(v, n):
    o = off(v)
    return data[o:o + n] if o is not None else b""


# .pdata
pd = pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]
po = off(BASE + pd.VirtualAddress)
funcs = []
for i in range(pd.Size // 12):
    b, e, u = struct.unpack_from("<III", data, po + i * 12)
    funcs.append((BASE + b, BASE + e, BASE + u))
funcs.sort()
starts = [f[0] for f in funcs]


def chunk_of(v):
    i = bisect.bisect_right(starts, v) - 1
    if i >= 0 and funcs[i][0] <= v < funcs[i][1]:
        return funcs[i]
    return None


def primary(f):
    # follow chained unwind info (flag UNW_FLAG_CHAININFO = 4) to the primary function start
    while True:
        u = read(f[2], 4)
        if not u:
            return f
        flags = u[0] >> 3
        if not (flags & 4):
            return f
        cnt = u[2]
        o = 4 + ((cnt + 1) & ~1) * 2
        b, e, uu = struct.unpack("<III", read(f[2] + o, 12))
        f = (BASE + b, BASE + e, BASE + uu)


def strat(v):
    b = read(v, 160)
    if len(b) < 4:
        return None
    # utf16
    s = []
    for i in range(0, len(b) - 1, 2):
        c = b[i] | (b[i + 1] << 8)
        if c == 0:
            break
        if not (32 <= c < 127):
            s = None
            break
        s.append(chr(c))
    if s and len(s) >= 3:
        return 'L"' + "".join(s) + '"'
    s = []
    for c in b:
        if c == 0:
            break
        if not (32 <= c < 127):
            s = None
            break
        s.append(chr(c))
    if s and len(s) >= 4:
        return '"' + "".join(s) + '"'
    return None


if __name__ == "__main__":
    c = chunk_of(VA)
    if c is None:
        print("no pdata entry for", hex(VA))
        lo, hi = VA, VA + 0x200
    else:
        p = primary(c)
        print("chunk %x-%x  primary %x" % (c[0], c[1], p[0]))
        lo, hi = c[0], min(c[1], c[0] + MAXLEN)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    for ins in md.disasm(read(lo, hi - lo), lo):
        note = ""
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_RIP:
                t = ins.address + ins.size + op.mem.disp
                s = strat(t)
                note = " ; [%x]%s" % (t, (" " + s) if s else "")
        if ins.mnemonic in ("call", "jmp") and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            t = ins.operands[0].imm
            cc = chunk_of(t)
            if cc and cc[0] == t:
                note = " ; fn"
        mark = " <<<" if ins.address == VA else ""
        print("%x: %-22s %s %s%s%s" % (ins.address, ins.bytes.hex()[:22], ins.mnemonic, ins.op_str, note, mark))
