"""quietkey.py -- a key for Silent Hill 2 without the front window: the key messages are posted to the game's own window
(2026-12-25; the connector's key press pulls the game to the front every time, which nobody can work beside).
tap(name) from a script, or `python quietkey.py enter`. `handback` = the game has the front: the next window gets it.
Works while the game believes it is in front (native/src/behind.cpp). Do not run it with --help."""
import ctypes, sys, time
from ctypes import wintypes as W
u, k = ctypes.windll.user32, ctypes.windll.kernel32
# 2026-12-27 (F-706): the key that lets this program hand the front window on. It was Alt (0x12) until today, and an Enter
# posted to the game while Alt was down was the game's own full-screen toggle (Alt+Enter): the window flipped between a
# 1920x1080 window and a borderless full screen at every Enter of a start. 0xE8 is a key code no keyboard and no program uses.
UNLOCK_VK = 0xE8
VK = {"enter": 0x0D, "escape": 0x1B, "up": 0x26, "down": 0x28, "left": 0x25, "right": 0x27, "space": 0x20, "tab": 0x09}
EXTENDED = {"up", "down", "left", "right"}


def window():
    found = []

    @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def each(h, _):
        c = ctypes.create_unicode_buffer(64); u.GetClassNameW(h, c, 64)
        if c.value == "UnrealWindow" and u.IsWindowVisible(h):
            p = W.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p))
            a = k.OpenProcess(0x1000, False, p.value); b = ctypes.create_unicode_buffer(400); n = W.DWORD(400)
            if a: k.QueryFullProcessImageNameW(a, 0, b, ctypes.byref(n)); k.CloseHandle(a)
            if b.value.lower().endswith("shproto-win64-shipping.exe"): found.append(h)
        return True
    u.EnumWindows(each, 0)
    return found[0] if found else None


def tap(name, held=0.06):
    h = window()
    if not h: return False
    vk = VK[name] if name in VK else ord(name.upper()) if len(name) == 1 and name.isalnum() else None   # 2027-01-01: letters and digits too (e = interact)
    if vk is None: raise KeyError(name)
    scan = u.MapVirtualKeyW(vk, 0); lp = 1 | scan << 16 | (1 << 24 if name in EXTENDED else 0)
    u.PostMessageW(h, 0x100, vk, lp); time.sleep(held); u.PostMessageW(h, 0x101, vk, W.LPARAM(lp | 0xC0000000))
    return True


def handback():
    g = window(); h = g
    if u.GetForegroundWindow() != g: print("the game is not in front"); return
    while h:
        h = u.GetWindow(h, 2)
        t = ctypes.create_unicode_buffer(80); u.GetWindowTextW(h, t, 80)
        if h and u.IsWindowVisible(h) and t.value and not u.IsIconic(h):
            u.keybd_event(UNLOCK_VK, 0, 0, 0); u.SetForegroundWindow(h); u.keybd_event(UNLOCK_VK, 0, 2, 0); print("the front is given back"); return
    print("no other window is open")


if __name__ == "__main__":
    if sys.argv[1] == "handback": handback()
    else: print(sys.argv[1], "sent" if tap(sys.argv[1]) else "NOT sent: no game window")
