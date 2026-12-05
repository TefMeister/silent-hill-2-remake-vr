"""vsrange.py <start-hex> <end-hex> [name=value]: both eyes' records between two offsets, as floats and as 32-bit
   numbers, side by side; with a setting named, read once before and once 5 s after setting it (then put back), so the
   fields that follow the setting show. Only rows where something is non-zero are printed."""
import struct, sys, time
import viewstate as vs
from viewstate import sky

a, b = int(sys.argv[1], 16), int(sys.argv[2], 16)
L, R = vs.L, vs.R


def read():
    return vs.mem(L + a, b - a), vs.mem(R + a, b - a)


def show(tag, l, r, l0=None, r0=None):
    print(tag)
    for o in range(0, b - a, 4):
        fl, fr = struct.unpack_from("<f", l, o)[0], struct.unpack_from("<f", r, o)[0]
        il, ir = struct.unpack_from("<I", l, o)[0], struct.unpack_from("<I", r, o)[0]
        if il == 0 and ir == 0: continue
        ch = ""
        if l0 is not None and (l0[o:o + 4] != l[o:o + 4] or r0[o:o + 4] != r[o:o + 4]): ch = "  <- changed"
        print("  0x%04X  L %14.6g (%08X)   R %14.6g (%08X)%s%s" % (a + o, fl, il, fr, ir, "" if il == ir else "  differ", ch))


l0, r0 = read(); show("as the game runs", l0, r0)
if len(sys.argv) > 3:
    name, v = sys.argv[3].split("=")
    old = sky.cvar(name); sky.cmd("%s %s" % (name, v)); time.sleep(5.0)
    l1, r1 = read(); show("with %s" % sys.argv[3], l1, r1, l0, r0)
    sky.cmd("%s %g" % (name, old))
