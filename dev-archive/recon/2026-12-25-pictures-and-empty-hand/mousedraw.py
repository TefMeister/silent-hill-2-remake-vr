"""mousedraw.py -- does a mouse button draw a weapon, and does a button the game thinks is still held bring it back after a
put-away? (2026-12-25; SH2-117 / SH2-118.) Button messages are posted to the game's window only; the real mouse is not
touched. Hand emptied through the connector before each try. Do not run it with --help."""
import ctypes, os, runpy, subprocess, sys, time
from ctypes import wintypes as W
HERE = os.path.dirname(os.path.abspath(__file__))
sys.argv = ["emptyhand.py", "0"]
G = runpy.run_path(os.path.join(HERE, "..", "..", "tools", "sim", "emptyhand.py"))
call, say, manager, combat = G["call"], G["say"], G["manager"], G["combat"]
u = ctypes.windll.user32
found = []
CB = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)


def each(h, _):
    c = ctypes.create_unicode_buffer(64); u.GetClassNameW(h, c, 64)
    p = W.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p))
    if c.value == "UnrealWindow" and u.IsWindowVisible(h) and p.value in pids: found.append(h)
    return True


out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
pids = {int(l.split('","')[1]) for l in out.splitlines() if "SHProto" in l}
u.EnumWindows(CB(each), 0)
h = found[0]
AT = 300 << 16 | 400
RD, RU, LD, LU = 0x204, 0x205, 0x201, 0x202


def hand(): return call(manager, "GetEquippedWeaponName")


def away():
    if hand() != "None": call(manager, "RequestUnequipWeapon", {"Instant": True})
    time.sleep(0.6)


def watch(secs):
    t0, last = time.time(), None
    while time.time() - t0 < secs:
        now = (call(combat, "GetCombatInputMode"), hand())
        if now != last: say("   %.2f s: state %s, in hand %s" % (time.time() - t0, *now)); last = now
        time.sleep(0.05)


for name, down, up, wp in (("right button, 0.2 s", RD, RU, 2), ("left button, 0.2 s", LD, LU, 1)):
    away(); say(name, "| hand before:", hand())
    u.PostMessageW(h, down, wp, AT); time.sleep(0.2); u.PostMessageW(h, up, 0, AT); watch(3)
away(); say("right button pressed and NOT let go | hand before:", hand())
u.PostMessageW(h, RD, 2, AT); watch(2)
for i in range(3):
    say("put away, button still 'held', try", i + 1); call(manager, "RequestUnequipWeapon", {"Instant": True}); watch(2.5)
u.PostMessageW(h, RU, 0, AT); time.sleep(0.5)
say("button let go"); call(manager, "RequestUnequipWeapon", {"Instant": True}); watch(3)
