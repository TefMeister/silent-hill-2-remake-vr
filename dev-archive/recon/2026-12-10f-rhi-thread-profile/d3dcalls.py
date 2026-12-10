"""d3dcalls.py <samples.json> <pdb folder> [frame ms] [top]: which Direct3D 12 calls the thread's time goes into.

For every sample that is inside D3D12Core.dll (or the driver below it), the D3D12Core function the GAME called (the
D3D12Core frame nearest the game) is named from Microsoft's public symbols, and the game function that called it.
"""
import bisect, collections, ctypes, ctypes.wintypes as wt, json, os, sys
import rhiprof

dbg = ctypes.WinDLL("dbghelp", use_last_error=True)
H = wt.HANDLE(0x5348)   # any made-up id: symbols are loaded from files, no process is touched
dbg.SymInitializeW.argtypes = [wt.HANDLE, wt.LPCWSTR, wt.BOOL]
dbg.SymLoadModuleExW.argtypes = [wt.HANDLE, wt.HANDLE, wt.LPCWSTR, wt.LPCWSTR, ctypes.c_uint64, wt.DWORD, ctypes.c_void_p, wt.DWORD]
dbg.SymLoadModuleExW.restype = ctypes.c_uint64
dbg.SymFromAddr.argtypes = [wt.HANDLE, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64), ctypes.c_void_p]
dbg.SymSetOptions(0x2)
BASES = {}


def load(mod, path, pdbdir):
    if not BASES and not dbg.SymInitializeW(H, pdbdir, False): raise SystemExit("SymInitialize failed")
    base = 0x10000000 * (len(BASES) + 1)
    if not dbg.SymLoadModuleExW(H, None, path, None, base, 0, None, 0): raise SystemExit("cannot load symbols for " + path)
    BASES[mod.lower()] = base


def name(mod, off):
    base = BASES.get(mod.lower())
    if base is None: return mod
    buf = ctypes.create_string_buffer(88 + 1000)
    ctypes.cast(buf, ctypes.POINTER(ctypes.c_uint32))[0] = 88
    ctypes.cast(ctypes.byref(buf, 80), ctypes.POINTER(ctypes.c_uint32))[0] = 1000
    disp = ctypes.c_uint64(0)
    if dbg.SymFromAddr(H, base + off, ctypes.byref(disp), buf):
        return ctypes.string_at(ctypes.addressof(buf) + 84).decode(errors="replace")
    return "%s+%#x" % (mod, off)


def main():
    data = json.load(open(sys.argv[1])); pdbdir = sys.argv[2]
    fms = float(sys.argv[3]) if len(sys.argv) > 3 else 0.0
    top = int(sys.argv[4]) if len(sys.argv) > 4 else 30
    load("D3D12Core.dll", r"C:\Windows\System32\D3D12Core.dll", pdbdir)
    for extra in ("dxgi.dll", "win32u.dll", "ntdll.dll", "d3d12.dll"):
        try: load(extra, os.path.join(r"C:\Windows\System32", extra), pdbdir)
        except SystemExit: pass
    starts = rhiprof.pdata_starts(rhiprof.EXE)
    n = len(data["stacks"])
    api, caller, leafsys = collections.Counter(), collections.Counter(), collections.Counter()
    for st in data["stacks"]:
        mods = [m.lower() for m, _ in st]
        if st[0][0].lower() in ("win32u.dll", "ntdll.dll"):
            leafsys[name(st[0][0], st[0][1])] += 1
        if "d3d12core.dll" not in mods: continue
        # the D3D12Core frame nearest the game = the last D3D12Core frame walking from the leaf up
        last = max(i for i, m in enumerate(mods) if m == "d3d12core.dll")
        api[name("D3D12Core.dll", st[last][1])] += 1
        for m, off in st[last + 1:]:
            if m.lower().startswith("shproto"):
                i = bisect.bisect_right(starts, off) - 1
                caller["game+%#x" % starts[i]] += 1
                break
    def show(title, c):
        print(title)
        for k, v in c.most_common(top):
            p = 100.0 * v / n
            print("  %5.1f %%%s  %s" % (p, "  %5.2f ms" % (p * fms / 100) if fms else "", k))
    show("-- Direct3D 12 calls the game made (inclusive, with the driver under them): total %.1f %%" % (100.0 * sum(api.values()) / n), api)
    show("-- the game function that made the call:", caller)
    show("-- samples sitting in the kernel doorways (win32u / ntdll), by function:", leafsys)


if __name__ == "__main__":
    main()
