"""dumpwalk.py [n newest, 40]: the New Game crash (exe + 4C60C37): where was the engine's walk over its end-of-frame list? [ID SH2-142]
The loop keeps its place on the stack (rbp + 0x10 list, + 0x18 word, + 0x20 marks, + 0x28 mask, + 0x2C place) and the end it must reach in r14.
Reads files only."""
import glob, os, sys
import dumpwho as w
n = 0
for d in sorted(glob.glob(os.path.join(w.C, "*", "UEMinidump.dmp")), key=os.path.getmtime, reverse=True)[:int(sys.argv[1]) if len(sys.argv) > 1 else 40]:
    x = open(os.path.join(os.path.dirname(d), "CrashContext.runtime-xml"), errors="replace").read()
    if "4c60c37" not in x.lower(): continue
    m = w.Dump(d); r = m.reg; b = r["rbp"]; n += 1
    lo = lambda v: None if v is None else v & 0xffffffff
    hi = lambda v: None if v is None else v >> 32
    print(os.path.basename(os.path.dirname(d))[-8:], "rip", m.name(r["rip"]), "| rbx %x" % r["rbx"], "| place", r["rcx"] // 2, "end", r["r14"] & 0xffffffff, "| on the stack: place", hi(m.q(b + 0x28)), "mask %x" % (lo(m.q(b + 0x28)) or 0),
          "word", lo(m.q(b + 0x18)), "| list %x rdi %x" % (m.q(b + 0x10) or 0, r["rdi"]), "| data %x" % r["rax"], "first bits", "%x" % (m.q(r["r15"]) or 0))
    st = [m.q(r["rsp"] + 8 * k) for k in range(70)]
    print("   ", " ".join(m.name(v) for v in st if v and m.name(v).startswith("exe"))[:300])
print(n, "crash(es) of this kind")
