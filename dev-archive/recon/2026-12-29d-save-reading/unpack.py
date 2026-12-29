"""unpack.py <folder>: every *.sav in the folder (COPIES, never the live ones) -> <name>.bin, the zlib stream inside.
A Silent Hill 2 slot file is: 'VASb' wrapper, class name, header (label, checkpoint, playthrough id, time), one zlib stream."""
import sys, zlib, glob, os, struct
for p in sorted(glob.glob(os.path.join(sys.argv[1], "*.sav"))):
    d = open(p, "rb").read()
    i = d.find(b"\x78\x9c")
    if i < 0:
        print(os.path.basename(p), "no zlib stream", d[:16]); continue
    o = zlib.decompressobj(); b = o.decompress(d[i:])
    open(p[:-4] + ".bin", "wb").write(b)
    print("%-40s head %4d  packed %7d  body %8d  left %d  head-size-field %d" % (os.path.basename(p), i, len(d) - i, len(b), len(o.unused_data), struct.unpack_from("<I", d, i - 4)[0]))
