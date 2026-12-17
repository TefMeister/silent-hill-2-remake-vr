"""heldkey.py: hold a key on the game's window by posted key messages (no focus taken, the mouse and keyboard stay
free), repeating the key-down like a held key does. 2026-12-17: the connector's /api/input/key only taps."""
import ctypes, ctypes.wintypes as w, subprocess, time
u = ctypes.windll.user32
EXE = "SHProto-Win64-Shipping.exe"
VK = {"w": 0x57, "s": 0x53, "a": 0x41, "d": 0x44, "shift": 0x10, "e": 0x45, "space": 0x20}
SCAN = {"w": 0x11, "s": 0x1F, "a": 0x1E, "d": 0x20, "shift": 0x2A, "e": 0x12, "space": 0x39}

def window():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + EXE, "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    pid = int(out.split(",")[1].strip('"')); found = []
    def cb(h, l):
        q = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(q))
        if q.value == pid and u.IsWindowVisible(h):
            t = ctypes.create_unicode_buffer(200); u.GetWindowTextW(h, t, 200)
            if not t.value.startswith("OpenXR Simulator"): found.append(h)
        return True
    u.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)(cb), 0)
    return found[0]

def hold(keys, secs, h=None):
    h = h or window(); t_end = time.time() + secs; first = True
    while time.time() < t_end:
        for k in keys:
            lp = 1 | (SCAN[k] << 16) | (0 if first else 1 << 30)
            u.PostMessageW(h, 0x100, VK[k], lp)
        first = False; time.sleep(0.033)
    for k in keys: u.PostMessageW(h, 0x101, VK[k], 1 | (SCAN[k] << 16) | (1 << 30) | (1 << 31))
