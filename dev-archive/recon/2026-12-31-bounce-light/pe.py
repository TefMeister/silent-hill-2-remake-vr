"""pe.py -- shared helpers for this folder: the game's program file loaded once (cached as a pickle in the temp folder),
the function table (.pdata), UTF-16 / ASCII strings, and every rip-relative reference in the code to a set of addresses.
Reads the exe only. The exe path comes from the SH2_EXE environment variable or the usual Steam place."""
import bisect
import os
import pickle
import struct
import tempfile

import numpy as np
import pefile

EXE = os.environ.get("SH2_EXE", r"C:\Steam\steamapps\common\SILENT HILL 2\SHProto\Binaries\Win64\SHProto-Win64-Shipping.exe")
_CACHE = os.path.join(tempfile.gettempdir(), "sh2_pe_cache_%d.pkl" % os.path.getsize(EXE))

if os.path.exists(_CACHE):
    BASE, secs, funcs = pickle.load(open(_CACHE, "rb"))
else:
    _pe = pefile.PE(EXE, fast_load=True)
    BASE = _pe.OPTIONAL_HEADER.ImageBase
    secs = [(BASE + s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData, s.Characteristics) for s in _pe.sections]
    _pd = _pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]
    funcs = None
    pickle.dump((BASE, secs, (_pd.VirtualAddress, _pd.Size)), open(_CACHE, "wb"))
    funcs = (_pd.VirtualAddress, _pd.Size)

data = open(EXE, "rb").read()


def off(v):
    for va, vs, pr, rs, _ in secs:
        if va <= v < va + vs:
            r = v - va
            return pr + r if r < rs else None
    return None


def va_of(o):
    for va, vs, pr, rs, _ in secs:
        if pr <= o < pr + rs:
            return va + o - pr
    return None


def read(v, n):
    o = off(v)
    return data[o:o + n] if o is not None else b""


_po = off(BASE + funcs[0])
_n = funcs[1] // 12
_tab = np.frombuffer(data, dtype="<u4", count=_n * 3, offset=_po).reshape(_n, 3)
F_START = (_tab[:, 0].astype(np.int64) + BASE)
F_END = (_tab[:, 1].astype(np.int64) + BASE)
F_UNW = (_tab[:, 2].astype(np.int64) + BASE)
_starts = F_START.tolist()


def chunk_of(v):
    i = bisect.bisect_right(_starts, v) - 1
    if i >= 0 and F_START[i] <= v < F_END[i]:
        return int(F_START[i]), int(F_END[i]), int(F_UNW[i])
    return None


def primary(v):
    """the start of the function that holds v (chained unwind records followed)"""
    f = chunk_of(v)
    if f is None:
        return None
    while True:
        u = read(f[2], 4)
        if not u or not ((u[0] >> 3) & 4):
            return f[0]
        o = 4 + ((u[2] + 1) & ~1) * 2
        b, e, uu = struct.unpack("<III", read(f[2] + o, 12))
        f = (BASE + b, BASE + e, BASE + uu)


def strat(v, limit=200):
    b = read(v, limit)
    if len(b) < 4:
        return None
    s = []
    for i in range(0, len(b) - 1, 2):
        c = b[i] | (b[i + 1] << 8)
        if c == 0:
            break
        if not (32 <= c < 127):
            s = None
            break
        s.append(chr(c))
    if s and len(s) >= 3:
        return 'L"' + "".join(s) + '"'
    s = []
    for c in b:
        if c == 0:
            break
        if not (32 <= c < 127):
            s = None
            break
        s.append(chr(c))
    if s and len(s) >= 4:
        return '"' + "".join(s) + '"'
    return None


_code = None


def _targets():
    """for every byte position in the code sections: the address a disp32 ending there would point at"""
    global _code
    if _code is None:
        _code = []
        for va, vs, pr, rs, ch in secs:
            if not (ch & 0x20000000):
                continue
            a = np.frombuffer(data, dtype=np.uint8, count=rs, offset=pr)
            n = len(a) - 4
            d = (a[:n].astype(np.int64) | (a[1:n + 1].astype(np.int64) << 8) | (a[2:n + 2].astype(np.int64) << 16) | (a[3:n + 3].astype(np.int64) << 24))
            d = np.where(d >= 2 ** 31, d - 2 ** 32, d)
            tgt = va + np.arange(n, dtype=np.int64) + 4 + d
            _code.append((va, pr, tgt))
    return _code


def refs(targets):
    """{target: [address of the disp32's first byte, ...]} for rip-relative operands (the instruction starts 2 to 4 bytes before)"""
    out = {t: [] for t in targets}
    tarr = np.array(sorted(targets), dtype=np.int64)
    for va, pr, tgt in _targets():
        hit = np.nonzero(np.isin(tgt, tarr))[0]
        for i in hit.tolist():
            out[int(tgt[i])].append(va + i)
    return out


def find_wide(prefix):
    """every UTF-16 string in the file that starts with prefix: [(va, text)]"""
    needle = prefix.encode("utf-16-le")
    res, at = [], 0
    while True:
        at = data.find(needle, at)
        if at < 0:
            break
        end = at
        while data[end:end + 2] != b"\0\0" and end - at < 400:
            end += 2
        v = va_of(at)
        if v is not None:
            res.append((v, data[at:end].decode("utf-16-le", "replace")))
        at += 2
    return res
