"""mem.py: read (and, only with `poke`, write) bytes of the running game by RVA. No debugger.
  mem.py read <rva-hex>[:n] ...        print n bytes (default 1) at each RVA
  mem.py poke <rva-hex> <hexbytes>     write bytes (code pages are made writable for the write, then put back)
"""
import ctypes, sys, subprocess
from ctypes import wintypes as w
k32 = ctypes.WinDLL("kernel32", use_last_error=True); psapi = ctypes.WinDLL("psapi")
NAME = "SHProto-Win64-Shipping.exe"
k32.OpenProcess.restype = w.HANDLE
k32.ReadProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
k32.WriteProcessMemory.argtypes = k32.ReadProcessMemory.argtypes
k32.VirtualProtectEx.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_size_t, w.DWORD, ctypes.POINTER(w.DWORD)]
psapi.EnumProcessModules.argtypes = [w.HANDLE, ctypes.POINTER(ctypes.c_void_p), w.DWORD, ctypes.POINTER(w.DWORD)]

def pid():
    out = subprocess.run(["tasklist", "/FI", f"IMAGENAME eq {NAME}", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    for line in out.splitlines():
        p = line.split('","')
        if len(p) > 1 and p[0].strip('"') == NAME: return int(p[1])
    sys.exit("the game is not running")

class Game:
    def __init__(self):
        self.h = k32.OpenProcess(0x1F0FFF, False, pid())
        if not self.h: sys.exit("cannot open the game")
        mods = (ctypes.c_void_p * 4)(); need = w.DWORD()
        psapi.EnumProcessModules(self.h, mods, ctypes.sizeof(mods), ctypes.byref(need))
        self.base = mods[0]
    def read(self, rva, n=1):
        buf = (ctypes.c_ubyte * n)(); got = ctypes.c_size_t()
        if not k32.ReadProcessMemory(self.h, self.base + rva, buf, n, ctypes.byref(got)): raise OSError(ctypes.get_last_error())
        return bytes(buf)
    def poke(self, rva, data):
        old = w.DWORD(); got = ctypes.c_size_t()
        k32.VirtualProtectEx(self.h, self.base + rva, len(data), 0x40, ctypes.byref(old))
        ok = k32.WriteProcessMemory(self.h, self.base + rva, data, len(data), ctypes.byref(got))
        k32.VirtualProtectEx(self.h, self.base + rva, len(data), old.value, ctypes.byref(old))
        k32.FlushInstructionCache(self.h, ctypes.c_void_p(self.base + rva), len(data))
        if not ok: raise OSError(ctypes.get_last_error())

if __name__ == "__main__":
    g = Game()
    if sys.argv[1] == "read":
        for a in sys.argv[2:]:
            r, _, n = a.partition(":")
            print(a, g.read(int(r, 16), int(n or 1)).hex())
    elif sys.argv[1] == "poke":
        r = int(sys.argv[2], 16); d = bytes.fromhex(sys.argv[3])
        print("was", g.read(r, len(d)).hex()); g.poke(r, d); print("now", g.read(r, len(d)).hex())
