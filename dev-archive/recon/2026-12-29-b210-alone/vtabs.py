"""vtabs.py <rva hex> ... : where the exe's data holds these functions' addresses (tables of virtual functions), with the slot counted from
the table's start (the first pointer after a non-pointer). File only. [ID SH2-145]"""
import sys, pefile, numpy as np
pe = pefile.PE(r"C:\Steam\steamapps\common\SILENT HILL 2\SHProto\Binaries\Win64\SHProto-Win64-Shipping.exe", fast_load=True)
B = pe.OPTIONAL_HEADER.ImageBase; t = pe.sections[0]; lo, hi = B + t.VirtualAddress, B + t.VirtualAddress + t.Misc_VirtualSize
r = next(s for s in pe.sections if s.Name.startswith(b".rdata")); d = r.get_data(); q = np.frombuffer(d[:len(d) // 8 * 8], "<u8")
for a in sys.argv[1:]:
    f = int(a, 16); print("=== %x" % f)
    for i in np.flatnonzero(q == B + f)[:40]:
        s = int(i)
        while s > 0 and lo <= int(q[s - 1]) < hi: s -= 1
        print("   at %x, table starts %x, byte offset +%x" % (r.VirtualAddress + 8 * int(i), r.VirtualAddress + 8 * s, 8 * (int(i) - s)))
