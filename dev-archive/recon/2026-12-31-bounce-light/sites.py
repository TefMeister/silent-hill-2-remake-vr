"""sites.py [--header <file>] : the bounce light's making calls that bouncewipe.cpp stands in. For each call it checks, in the game's
program file, that the five bytes are a call to the making function (exe + 0x1071CA0), finds the picture's name (the last
`lea r8, [name]` before the call), and prints the table; --header writes native/src/bouncewipe_sites.h from it.
LEVELS: 1 = the full-size pictures (sized for both eyes, an eye fills its own rectangle), 2 = also the probe sheets,
3 = also the trace-side pictures."""
import sys

import capstone

import pe

MAKE = 0x141071CA0
BEFORE_N = 8
# (level, the call's address)
SITES = [
    (1, 0x1435A1940), (1, 0x1435A1AAE), (1, 0x1435A1B6C), (1, 0x1435A1BF8),                     # the main function: bent normal, the three final pictures
    (1, 0x1435A8F46), (1, 0x1435A8F6B), (1, 0x1435A8FBE), (1, 0x1435A9034), (1, 0x1435A9050),   # the time blend's five
    (2, 0x14359F209), (2, 0x14359F2A1), (2, 0x14359F339), (2, 0x14359F3D1), (2, 0x14359FB36),   # probe sheets made in the main function
    (2, 0x14354B3B1), (2, 0x14354B43C), (2, 0x14354B45A), (2, 0x14354B85D), (2, 0x14354BB9D),   # probe sheets made in the filter function
    (2, 0x14354C6DA), (2, 0x14354C95D), (2, 0x14354C9F5), (2, 0x14354CA8A), (2, 0x14354CED0),
    (3, 0x1435A1667), (3, 0x1435A1733), (3, 0x143592969), (3, 0x143592E59), (3, 0x143593489), (3, 0x14359AF1A),
]

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
md.detail = True


def name_before(call):
    start = pe.primary(call)
    lo = max(start, call - 0x400)
    best = None
    # walk from a few possible starts so the decoding is in step by the time it reaches the call
    for back in range(0x400, 0x30, -1):
        s = call - back
        if s < start:
            continue
        last, ok = None, False
        for ins in md.disasm(pe.read(s, back + 5), s):
            if ins.address == call:
                ok = ins.mnemonic == "call"
                break
            if ins.address > call:
                break
            if ins.mnemonic == "lea" and ins.op_str.startswith("r8, [rip"):
                t = ins.address + ins.size + ins.operands[1].mem.disp
                st = pe.strat(t)
                if st and st.startswith('L"Lumen.'):
                    last = (t, st[2:-1])
        if ok and last:
            best = last
            break
    return best


rows = []
for level, call in SITES:
    b = pe.read(call - BEFORE_N, BEFORE_N + 5)
    rel = int.from_bytes(b[BEFORE_N + 1:BEFORE_N + 5], "little", signed=True)
    assert b[BEFORE_N] == 0xE8 and call + 5 + rel == MAKE, "not a making call: %x" % call
    nm = name_before(call)
    assert nm, "no name found before %x" % call
    rows.append((level, call, b[:BEFORE_N], nm[0], nm[1]))
    print("%d  %x  fn %x  %-62s before %s" % (level, call, pe.primary(call), nm[1], b[:BEFORE_N].hex()))

if "--header" in sys.argv:
    out = sys.argv[sys.argv.index("--header") + 1]
    with open(out, "w", newline="\n") as f:
        f.write("// bouncewipe_sites.h -- MADE BY dev-archive/recon/2026-12-31-bounce-light/sites.py FROM THE GAME'S PROGRAM FILE; do not edit by hand.\n")
        f.write("// One line for each making call of the bounce light that bouncewipe.cpp can stand in: the level it belongs to, where the call's E8 byte is\n")
        f.write("// (from the exe's start), the %d bytes before it that it was found with, and where the picture's name lies (the stand-in knows a picture by it).\n" % BEFORE_N)
        f.write("#pragma once\n\n#include <cstdint>\n\nnamespace sh2vr::bouncewipe_sites {\n\n")
        f.write("constexpr int BEFORE_N = %d;\nstruct Site { int level; unsigned call_rva; uint8_t before[BEFORE_N]; unsigned name_rva; const char* name; };\n" % BEFORE_N)
        f.write("constexpr Site SITES[] = {\n")
        for level, call, before, nva, name in rows:
            f.write("    {%d, 0x%X, {%s}, 0x%X, \"%s\"},\n" % (level, call - pe.BASE, ", ".join("0x%02X" % x for x in before), nva - pe.BASE, name.replace("Lumen.ScreenProbeGather.", "")))
        f.write("};\nconstexpr int COUNT = sizeof SITES / sizeof SITES[0];\n\n} // namespace sh2vr::bouncewipe_sites\n")
    print("written:", out)
