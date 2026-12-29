"""dumpwho.py [n newest, 20] : from the game's crash dumps, WHO was asking when the streaming tick crashed (exe + 2AFCF52)? [ID SH2-145]
Reads the dump's registers and the stack, takes the asking object (rbx of the function that called for the manager) and whatever of its
memory the dump holds: its vtable (as exe + address), class and outer. Reads files only."""
import glob, os, struct, sys
C = os.path.join(os.environ["LOCALAPPDATA"], "SilentHill2", "Saved", "Crashes")


class Dump:
    def __init__(self, path):
        self.b = b = open(path, "rb").read(); n, at = struct.unpack_from("<II", b, 8); self.s = {}
        for i in range(n):
            t, size, rva = struct.unpack_from("<III", b, at + 12 * i); self.s[t] = (size, rva)
        self.mem = []
        if 5 in self.s:
            r = self.s[5][1]
            for i in range(struct.unpack_from("<I", b, r)[0]): self.mem.append(struct.unpack_from("<QII", b, r + 4 + 16 * i))
        if 9 in self.s:
            r = self.s[9][1]; k, base = struct.unpack_from("<QQ", b, r)
            for i in range(k):
                a, z = struct.unpack_from("<QQ", b, r + 16 + 16 * i); self.mem.append((a, z, base)); base += z
        r = self.s[4][1]; self.mods = []
        for i in range(struct.unpack_from("<I", b, r)[0]):
            base, size, _, _, name = struct.unpack_from("<QIIII", b, r + 4 + 108 * i); ln = struct.unpack_from("<I", b, name)[0]
            self.mods.append((base, size, os.path.basename(b[name + 4:name + 4 + ln].decode("utf-16-le"))))
        r = self.s[6][1]; self.tid = struct.unpack_from("<I", b, r)[0]; csize, crva = struct.unpack_from("<II", b, r + 160)
        g = struct.unpack_from("<17Q", b, crva + 0x78)
        self.reg = dict(zip("rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14 r15 rip".split(), g))

    def q(self, a):
        for base, z, rva in self.mem:
            if base <= a <= base + z - 8: return struct.unpack_from("<Q", self.b, rva + a - base)[0]
        return None

    def name(self, a):
        if a is None: return "not in the dump"
        for base, z, n in self.mods:
            if base <= a < base + z: return "%s+%X" % ("exe" if "SHProto" in n else n, a - base)
        return hex(a)


if __name__ == "__main__":
    for d in sorted(glob.glob(os.path.join(C, "*", "UEMinidump.dmp")), key=os.path.getmtime, reverse=True)[:int(sys.argv[1]) if len(sys.argv) > 1 else 20]:
        x = open(os.path.join(os.path.dirname(d), "CrashContext.runtime-xml"), errors="replace").read()
        if "2afcf52" not in x: continue
        m = Dump(d); r = m.reg; print(os.path.basename(os.path.dirname(d))[13:21], "rip", m.name(r["rip"]), "memory pieces", len(m.mem), "of", sum(z for _, z, _ in m.mem) // 1024, "KB")
        who = m.q(r["rsp"] + 0x30) if "b8574f" in x else r["rbx"]      # B85740 keeps its caller's rbx there; 2AE8970 has not touched rbx yet (checked below by its vtable)
        for tag, a in (("asking object", who), ("rbx", r["rbx"]), ("rsi", r["rsi"]), ("rdi", r["rdi"])):
            if a: print("   %-14s %x: vtable %s, +10 class %s, +20 outer %s, +28 %s" % (tag, a, m.name(m.q(a)), m.name(m.q(a + 0x10)), m.name(m.q(a + 0x20)), m.name(m.q(a + 0x28))))
        st = [m.q(r["rsp"] + 8 * k) for k in range(90)]
        print("   stack:", " ".join(m.name(v) for v in st if v and m.name(v).startswith("exe"))[:400])
