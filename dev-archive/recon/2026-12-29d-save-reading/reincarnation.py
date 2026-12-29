"""reincarnation.py <body.bin> ... : the spawner OUR mod made (at -10055 30815 106), its whole stored record with its parts, byte by byte: every tagged field after its own list. [SH2-149 step 7]"""
import struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
AT = struct.pack("<3d", -10055.0, 30815.0, 106.0)
for p in sys.argv[1:]:
    b = open(p, "rb").read(); i = 0; print("==", os.path.basename(p))
    while True:
        i = b.find(AT, i)
        if i < 0: break
        e = b.find(b"MaiReincarnation\0", i, i + 1500)
        if e < 0: i += 8; continue
        print(" record at", i, "guid", b[i - 57:i - 41].hex(), "part at", e)
        s = b[e:e + 700]; j = 0
        for name in (b"_ReviveCounter", b"_EnterCounter", b"_OverridenMaxNumber", b"_OverridenParams", b"_OverridenMinNumber", b"_Enabled", b"_Killed", b"_LastDeathTime"):
            k = s.find(name + b"\0")
            if k >= 0: print("   ", name.decode(), s[k + len(name) + 1:k + len(name) + 50].hex())
        print("    raw", s[:420].hex()); i += 8
