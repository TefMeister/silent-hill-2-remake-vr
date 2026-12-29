"""header.py <save.sav> ...: the clear header of a slot: the save's own date and the 8-byte number after the second 'dead' mark
(0xDEAD), read as a time span (100 ns steps)."""
import sys, struct, datetime, os
for f in sys.argv[1:]:
    d = open(f, "rb").read(); z = d.find(b"\x78\x9c"); h = d[:z]
    i = h.find(b"\xad\xde", 20); span = struct.unpack_from("<q", h, i + 2)[0]
    when = None
    for k in range(20, i - 8):
        t = struct.unpack_from("<q", h, k)[0]
        if 638000000000000000 < t < 640000000000000000: when = datetime.datetime(1, 1, 1) + datetime.timedelta(microseconds=t // 10); break
    print("%-44s date %s  span %s" % (os.path.basename(os.path.dirname(f)) + "/" + os.path.basename(f) if 0 else os.path.basename(f), when and when.strftime("%Y-%m-%d %H:%M"), datetime.timedelta(microseconds=span // 10)))
