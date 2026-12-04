"""f6.py [n]: post F6 (holsters.cpp's pretend right grip: each key press toggles it) to the game's window n times,
   0.4 s apart, without taking the focus. A tap = 2 (pressed, let go)."""
import ctypes, ctypes.wintypes as w, subprocess, sys, time
u = ctypes.windll.user32
out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
pid = int(out.split(",")[1].strip('"'))
found = []
def cb(h, l):
    q = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(q))
    if q.value == pid and u.IsWindowVisible(h):
        t = ctypes.create_unicode_buffer(200); u.GetWindowTextW(h, t, 200)
        if t.value and not t.value.startswith("OpenXR Simulator"): found.append(h)
    return True
u.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)(cb), 0)
for i in range(int(sys.argv[1]) if len(sys.argv) > 1 else 1):
    for h in found:
        u.PostMessageW(h, 0x100, 0x75, 0x00400001); time.sleep(0.08); u.PostMessageW(h, 0x101, 0x75, 0xC0400001)
    time.sleep(0.4)
print("F6 x", sys.argv[1] if len(sys.argv) > 1 else 1, "to", len(found), "window(s)")
