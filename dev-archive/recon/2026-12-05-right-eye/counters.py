"""counters.py [end-hex=0x3000]: which whole-number fields of the two eyes' records count up, and by how much in 2 s.
   A field that counts in the left eye's record but stands still in the right's (or the other way) is a clock one eye
   is missing. Prints only 32-bit fields that changed in at least one record by a small whole number (1..2000)."""
import struct, sys, time
import viewstate as vs

end = int(sys.argv[1], 16) if len(sys.argv) > 1 else 0x3000
a = (vs.mem(vs.L, end), vs.mem(vs.R, end)); time.sleep(2.0); b = (vs.mem(vs.L, end), vs.mem(vs.R, end))
for o in range(0, end, 4):
    l0, r0 = struct.unpack_from("<i", a[0], o)[0], struct.unpack_from("<i", a[1], o)[0]
    l1, r1 = struct.unpack_from("<i", b[0], o)[0], struct.unpack_from("<i", b[1], o)[0]
    dl, dr = l1 - l0, r1 - r0
    if (0 < abs(dl) <= 2000 or 0 < abs(dr) <= 2000) and abs(l0) < 10 ** 8 and abs(r0) < 10 ** 8:
        print("0x%04X  L %10d -> %10d (%+5d)   R %10d -> %10d (%+5d)%s" % (o, l0, l1, dl, r0, r1, dr, "" if dl == dr else "   <- not the same step"))
