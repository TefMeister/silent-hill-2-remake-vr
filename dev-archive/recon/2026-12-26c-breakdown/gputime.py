"""gputime.py [seconds] : the engine's own whole-frame graphics-card time, read from the running game (read only).
The reader found it in the exe (engine-research inbox 2026-12-26-reader-gpu-timing-in-the-exe): a 32-bit count of
processor-clock ticks at exe + 0x82D09C0; ms = value x the double at exe + 0x8065310 x 1000. Neighbours in the same
units: render thread exe + 0x827068C, RHI thread exe + 0x8270690. Whether it is alive under the injector is what this
prints. The game's load address is asked from Windows (a module list, nothing attached); the bytes come through the
connector's memory read.   [ID SH2-163]  2026-12-26"""
import ctypes, ctypes.wintypes as w, json, struct, subprocess, sys, time, urllib.request

def pid():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    rows = [r.split('","') for r in out.strip().splitlines() if "SHProto" in r]
    return max(int(r[1]) for r in rows)   # the game, not its small launcher stub: the newer of the two

class ME(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("th32ModuleID", w.DWORD), ("th32ProcessID", w.DWORD), ("GlblcntUsage", w.DWORD), ("ProccntUsage", w.DWORD),
                ("modBaseAddr", ctypes.c_void_p), ("modBaseSize", w.DWORD), ("hModule", w.HMODULE), ("szModule", ctypes.c_wchar * 256), ("szExePath", ctypes.c_wchar * 260)]

def base(p):
    k = ctypes.windll.kernel32
    k.CreateToolhelp32Snapshot.restype = w.HANDLE
    h = k.CreateToolhelp32Snapshot(0x8 | 0x10, p)
    me = ME(); me.dwSize = ctypes.sizeof(ME)
    ok = k.Module32FirstW(w.HANDLE(h), ctypes.byref(me))
    b = me.modBaseAddr if ok else None
    k.CloseHandle(w.HANDLE(h))
    return b

def mem(addr, size):
    d = json.load(urllib.request.urlopen("http://127.0.0.1:8899/api/explorer/memory?address=0x%X&size=%d" % (addr, size), timeout=10))["dump"]
    out = b""
    for line in d.splitlines():
        hx = line[18:18 + 50].split("|")[0].split()
        out += bytes(int(x, 16) for x in hx[:16])
    return out[:size]

def sample(b):
    secs = struct.unpack("<d", mem(b + 0x8065310, 8))[0]
    g = struct.unpack("<I", mem(b + 0x82D09C0, 4))[0]
    rt, rhi = struct.unpack("<II", mem(b + 0x827068C, 8))
    return g * secs * 1000, rt * secs * 1000, rhi * secs * 1000, secs

if __name__ == "__main__":
    b = base(pid())
    if not b: sys.exit("the game's load address could not be read")
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 5
    vals = []
    for _ in range(n * 2):
        g, rt, rhi, secs = sample(b); vals.append((g, rt, rhi)); time.sleep(0.5)
    print("seconds per tick %.3g; card ms: %s" % (secs, " ".join("%.2f" % v[0] for v in vals)))
    print("mean: card %.2f ms, render thread %.2f ms, RHI thread %.2f ms" % tuple(sum(v[i] for v in vals) / len(vals) for i in range(3)))
