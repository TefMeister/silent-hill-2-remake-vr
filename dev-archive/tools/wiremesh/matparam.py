"""matparam.py -- the numbers a material instance sets, read from its raw bytes (2026-12-25, SH2-098).

    wiremesh.exe imp <paks> <usmap> <instance name>     writes <name>.uasset.bin and <name>.uasset.names in the current folder
    python matparam.py <name>.uasset [name part]        every set parameter whose name holds that part

Why by hand: CUE4Parse 1.2.2 reads only the first property of this game's material instances. A set parameter lies in the file as its
name (number in the name list, 4 bytes, and 0), 02 ff ff ff ff (global, no index), the value (a float, or four for a vector), then a
16-byte id. One float or four is told by the reader of the list: both are printed.
"""
import struct, sys

GLOBAL = bytes([2]) + b"\xff" * 4


def main(argv):
    if not argv: sys.exit(__doc__)
    b = open(argv[0] + ".bin", "rb").read()
    part = argv[1].lower() if len(argv) > 1 else ""
    for line in open(argv[0] + ".names", encoding="utf-8").read().splitlines():
        i, name = line.split(" ", 1)
        if part not in name.lower(): continue
        k = b.find(struct.pack("<II", int(i), 0) + GLOBAL)
        if k < 0: continue
        four = struct.unpack_from("<4f", b, k + 13)
        print("%-32s %-10.4g as a vector: %s" % (name, four[0], " ".join("%.4g" % v for v in four)))


if __name__ == "__main__":
    main(sys.argv[1:])
