"""exexref.py: quick static look-ups in the game's exe, with nothing running (pefile + capstone + numpy).

    python exexref.py strings <exe> <needle> [<needle> ...]      where each text sits (ASCII and UTF-16), as RVAs
    python exexref.py xref    <exe> <rva-hex> [<rva-hex> ...]    code that points at an RVA (RIP-relative), with its function
    python exexref.py sx      <exe> <needle> [...]               both in one go: strings, then who points at them
    python exexref.py dis     <exe> <rva-hex> [count]            disassemble from an RVA (count instructions, default 80)
    python exexref.py func    <exe> <rva-hex>                    the function (from the exe's unwind table) holding an RVA
    python exexref.py disf    <exe> <rva-hex>                    disassemble the whole function holding an RVA
    python exexref.py calls   <exe> <rva-hex>                    who calls / jumps to this RVA (E8 / E9)
    python exexref.py bytes   <exe> <rva-hex> [count]            raw bytes

A whole pass over the 140 MB exe takes a few seconds; far lighter than a full analysis tool.
RVAs are relative to the image base (the running game's address = module base + RVA).
"""
import sys, struct, bisect
import numpy as np
import pefile
import capstone


class Exe:
    def __init__(self, path):
        self.pe = pefile.PE(path, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.data = open(path, "rb").read()
        self.secs = []
        for s in self.pe.sections:
            name = s.Name.rstrip(b"\0").decode("latin1")
            self.secs.append((name, s.VirtualAddress, max(s.Misc_VirtualSize, s.SizeOfRawData), s.PointerToRawData,
                              s.SizeOfRawData, bool(s.Characteristics & 0x20000000)))
        self._pdata = None

    def off2rva(self, off):
        for name, va, vs, po, ps, ex in self.secs:
            if po <= off < po + ps:
                return va + (off - po)
        return None

    def rva2off(self, rva):
        for name, va, vs, po, ps, ex in self.secs:
            if va <= rva < va + ps:
                return po + (rva - va)
        return None

    def read(self, rva, n):
        o = self.rva2off(rva)
        return self.data[o:o + n] if o is not None else b""

    def pdata(self):
        if self._pdata is None:
            d = self.pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]
            raw = self.read(d.VirtualAddress, d.Size)
            a = np.frombuffer(raw[:len(raw) // 12 * 12], dtype="<u4").reshape(-1, 3)
            self._pdata = (a[:, 0].tolist(), a[:, 1].tolist(), a[:, 2].tolist())
        return self._pdata

    def func(self, rva):
        """(begin, end) of the unwind entry holding rva; chained entries are walked back to the parent's begin."""
        b, e, u = self.pdata()
        i = bisect.bisect_right(b, rva) - 1
        if i < 0 or not (b[i] <= rva < e[i]):
            return None
        beg, end = b[i], e[i]
        # follow UNW_FLAG_CHAININFO back to the primary entry
        for _ in range(8):
            ui = self.read(u[i] & ~1, 4)
            if len(ui) < 4:
                break
            flags = ui[0] >> 3
            if not (flags & 4):
                break
            ncodes = ui[2]
            off = 4 + ((ncodes + 1) & ~1) * 2
            ch = self.read((u[i] & ~1) + off, 12)
            if len(ch) < 12:
                break
            pb = struct.unpack("<I", ch[:4])[0]
            j = bisect.bisect_right(b, pb) - 1
            if j < 0 or b[j] != pb:
                break
            i = j
            beg = b[i]
        return beg, end

    def find_strings(self, needle):
        out = []
        for enc, tag in ((needle.encode("ascii"), "a"), (needle.encode("utf-16-le"), "w")):
            pos = 0
            while True:
                k = self.data.find(enc, pos)
                if k < 0:
                    break
                pos = k + 1
                # walk back to the string's start
                st = k
                if tag == "a":
                    while st > 0 and 32 <= self.data[st - 1] < 127:
                        st -= 1
                    en = self.data.find(b"\0", k)
                    txt = self.data[st:en].decode("latin1")
                else:
                    while st > 1 and 32 <= self.data[st - 2] < 127 and self.data[st - 1] == 0:
                        st -= 2
                    en = k
                    while en + 1 < len(self.data) and not (self.data[en] == 0 and self.data[en + 1] == 0):
                        en += 2
                    txt = self.data[st:en].decode("utf-16-le", "replace")
                rva = self.off2rva(st)
                if rva is not None:
                    out.append((rva, tag, txt[:120]))
        return sorted(set(out))

    def xrefs(self, targets):
        """Every place in executable sections whose 4 bytes are a RIP-relative displacement landing on a target."""
        tset = np.array(sorted(set(targets)), dtype=np.int64)
        hits = []
        for name, va, vs, po, ps, ex in self.secs:
            if not ex:
                continue
            buf = np.frombuffer(self.data, dtype=np.uint8, count=ps, offset=po)
            CH = 1 << 24
            for s in range(0, ps - 4, CH):
                e = min(ps - 3, s + CH)
                b0 = buf[s:e].astype(np.int64)
                b1 = buf[s + 1:e + 1].astype(np.int64)
                b2 = buf[s + 2:e + 2].astype(np.int64)
                b3 = buf[s + 3:e + 3].astype(np.int64)
                disp = b0 | (b1 << 8) | (b2 << 16) | (b3 << 24)
                disp = np.where(disp >= 1 << 31, disp - (1 << 32), disp)
                tgt = va + s + np.arange(e - s, dtype=np.int64) + 4 + disp
                m = np.isin(tgt, tset)
                for i in np.nonzero(m)[0]:
                    hits.append((int(va + s + i), int(tgt[i])))
        return hits

    def dis(self, rva, count=80, end=None):
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        n = (end - rva) if end else count * 15
        code = self.read(rva, n)
        out = []
        for ins in md.disasm(code, rva):
            out.append("%08x  %-8s %s" % (ins.address, ins.mnemonic, ins.op_str))
            if not end and len(out) >= count:
                break
        return out


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        return 2
    cmd, path, args = sys.argv[1], sys.argv[2], sys.argv[3:]
    x = Exe(path)
    if cmd in ("strings", "sx"):
        found = []
        for nd in args:
            for rva, tag, txt in x.find_strings(nd):
                print("string %08x %s %s" % (rva, tag, txt))
                found.append(rva)
        if cmd == "sx" and found:
            for at, tg in x.xrefs(found):
                f = x.func(at)
                print("xref at %08x -> %08x  func %s" % (at - 3, tg, ("%08x-%08x" % f) if f else "?"))
    elif cmd == "xref":
        for at, tg in x.xrefs([int(a, 16) for a in args]):
            f = x.func(at)
            print("xref at %08x -> %08x  func %s" % (at - 3, tg, ("%08x-%08x" % f) if f else "?"))
    elif cmd == "calls":
        for at, tg in x.xrefs([int(a, 16) for a in args]):
            op = x.read(at - 1, 1)
            if op in (b"\xe8", b"\xe9"):
                f = x.func(at)
                print("%s at %08x -> %08x  func %s" % ("call" if op == b"\xe8" else "jmp ", at - 1, tg, ("%08x-%08x" % f) if f else "?"))
    elif cmd == "dis":
        print("\n".join(x.dis(int(args[0], 16), int(args[1]) if len(args) > 1 else 80)))
    elif cmd == "func":
        f = x.func(int(args[0], 16))
        print(("%08x-%08x (%d bytes)" % (f[0], f[1], f[1] - f[0])) if f else "no unwind entry")
    elif cmd == "disf":
        f = x.func(int(args[0], 16))
        if not f:
            print("no unwind entry")
            return 1
        print("\n".join(x.dis(f[0], end=f[1])))
    elif cmd == "bytes":
        print(x.read(int(args[0], 16), int(args[1]) if len(args) > 1 else 64).hex(" "))
    return 0


if __name__ == "__main__":
    sys.exit(main())
