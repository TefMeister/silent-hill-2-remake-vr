"""frontback.py <seconds> -- while Silent Hill 2 starts: whenever its window (or the VR injector's) takes the front, the
window the person was last using gets it back, within 20 ms (2026-12-25; Village's bgaway.py `watch --on-screen`, but it
follows the person from window to window). The game stays where it is on the screen. Run it beside the start; it also puts
the switch file there that lets the game run on behind other windows (native/src/behind.cpp). `off` = switch file away.
Do not run it with --help."""
import ctypes, ctypes.wintypes as w, os, subprocess, sys, time
u, k = ctypes.windll.user32, ctypes.windll.kernel32
# 2026-12-27 (F-706): the key that lets this program hand the front window on. It was Alt (0x12) until today, and an Enter
# posted to the game while Alt was down was the game's own full-screen toggle (Alt+Enter): the window flipped between a
# 1920x1080 window and a borderless full screen at every Enter of a start. 0xE8 is a key code no keyboard and no program uses.
UNLOCK_VK = 0xE8
FILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "sh2vr_behind.txt")
OURS = ("shproto-win64-shipping.exe", "sh2vr.exe", "unrealvrinjector.exe", "uevrinjector.exe", "shproto.exe")
if sys.argv[1] == "off":
    if os.path.exists(FILE): os.remove(FILE)
    print("the game pauses behind other windows again"); sys.exit()
open(FILE, "w").write("a test run: the game runs on behind other windows (dev-archive/tools/sim/frontback.py)\n")


def exe_of(h):
    p = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p))
    a = k.OpenProcess(0x1000, False, p.value)
    if not a: return ""
    b = ctypes.create_unicode_buffer(400); n = w.DWORD(400)
    k.QueryFullProcessImageNameW(a, 0, b, ctypes.byref(n)); k.CloseHandle(a)
    return os.path.basename(b.value).lower()


mine, given, t0 = None, 0, time.time()
while time.time() - t0 < float(sys.argv[1]):
    h = u.GetForegroundWindow()
    if h:
        if exe_of(h) in OURS:
            if mine and u.IsWindow(mine):
                u.keybd_event(UNLOCK_VK, 0, 0, 0); u.SetForegroundWindow(mine); u.keybd_event(UNLOCK_VK, 0, 2, 0); given += 1
                print("%.1f s: the game took the front; given back" % (time.time() - t0), flush=True)
        else: mine = h
    time.sleep(0.02)
print("watch ended; front given back %d time(s)" % given)
