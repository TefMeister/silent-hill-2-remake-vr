"""keys.py KEY[xN] [GAP_S] ...: post keys to the game's window (no focus taken). e.g. keys.py enter 8 enter enter"""
import ctypes, ctypes.wintypes as w, subprocess, sys, time
u = ctypes.windll.user32
VK = {"enter": (13, 0x1C), "down": (0x28, 0x50), "up": (0x26, 0x48), "escape": (0x1B, 0x01), "space": (0x20, 0x39), "f": (0x46, 0x21)}

def windows():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    pid = int(out.split(",")[1].strip('"'))
    hs = []
    def cb(h, l):
        q = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(q))
        t = ctypes.create_unicode_buffer(200); u.GetWindowTextW(h, t, 200)
        if q.value == pid and u.IsWindowVisible(h) and not t.value.startswith("OpenXR Simulator"): hs.append(h)
        return True
    u.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)(cb), 0)
    return hs

gap = 1.0
for a in sys.argv[1:]:
    try: gap = float(a); continue
    except ValueError: pass
    vk, sc = VK[a]
    for h in windows():
        u.PostMessageW(h, 0x100, vk, (sc << 16) | 1); time.sleep(0.12); u.PostMessageW(h, 0x101, vk, (sc << 16) | 0xC0000001)
    print("%s sent" % a, flush=True); time.sleep(gap)
