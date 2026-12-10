"""ufuncparams.py <exe> <name>... : for each UFunction name, find UHT FFunctionParams that point at the name string
and print the parameter names it lists (read-only, static)."""
import sys, struct
data = open(sys.argv[1], "rb").read()
pe = struct.unpack_from("<I", data, 0x3C)[0]
nsec = struct.unpack_from("<H", data, pe + 6)[0]
optsz = struct.unpack_from("<H", data, pe + 20)[0]
base = struct.unpack_from("<Q", data, pe + 24 + 24)[0]
secs = []
for i in range(nsec):
    o = pe + 24 + optsz + 40 * i
    name = data[o:o+8].rstrip(b"\0").decode()
    vsz, va, rsz, raw = struct.unpack_from("<IIII", data, o + 8)
    secs.append((name, va, max(vsz, rsz), raw, rsz))
def off2va(off):
    for n, va, sz, raw, rsz in secs:
        if raw <= off < raw + rsz: return base + va + off - raw
def va2off(v):
    r = v - base
    for n, va, sz, raw, rsz in secs:
        if va <= r < va + rsz: return raw + r - va
def cstr(v):
    o = va2off(v)
    if o is None: return None
    e = data.find(b"\0", o, o + 200)
    s = data[o:e]
    return s.decode() if s and all(32 <= c < 127 for c in s) else None
for nm in sys.argv[2:]:
    key = nm.encode() + b"\0"
    pos = 0
    while True:
        o = data.find(key, pos)
        if o < 0: break
        pos = o + 1
        if o > 0 and data[o-1] != 0: continue
        v = off2va(o)
        ptr = struct.pack("<Q", v)
        p = 0
        while True:
            q = data.find(ptr, p)
            if q < 0: break
            p = q + 1
            # look in the next 12 qwords for a pointer to an array of pointers to param structs
            for k in range(1, 12):
                arr = struct.unpack_from("<Q", data, q + 8 * k)[0]
                ao = va2off(arr)
                if ao is None: continue
                cnt = struct.unpack_from("<i", data, q + 8 * k + 8)[0]
                if not (0 < cnt < 12): continue
                names = []
                for j in range(cnt):
                    pp = struct.unpack_from("<Q", data, ao + 8 * j)[0]
                    po = va2off(pp)
                    if po is None: names = None; break
                    s = cstr(struct.unpack_from("<Q", data, po)[0])
                    if s is None: names = None; break
                    names.append(s)
                if names:
                    print(f"{nm}: struct at file 0x{q:x}, {cnt} param(s): {names}")
                    break
