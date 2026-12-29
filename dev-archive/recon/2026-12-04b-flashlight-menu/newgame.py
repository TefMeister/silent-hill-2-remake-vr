"""newgame.py: from a freshly started game (simstart.ps1) through NEW GAME to the end of the opening cutscene, by keys
   posted to the game's window (no focus taken). KNOWN.md's route: Enter at the warning until the main menu exists,
   Down, Enter, Down x4, Enter (START GAME), about 32 s of loading, Enter at PRESS ANY BUTTON TO PLAY, the cutscene
   (about 3 min 40 s). Ends when the plugin's log says "cutscene ended" (or after 6 minutes). New Game does not
   replace the Continue save.
   newgame.py late <seconds>   (2026-12-29, SH2-142) no key at all until <seconds> after the mod's "the load screen came"
                               line, then Enter once a second until the cutscene began: the late key that crashed older builds."""
import ctypes, ctypes.wintypes as w, os, subprocess, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
u = ctypes.windll.user32
EXE = "SHProto-Win64-Shipping.exe"
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
VK = {"enter": (13, 0x1C), "down": (0x28, 0x50)}


def windows():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + EXE, "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    try: pid = int(out.split(",")[1].strip('"'))
    except (IndexError, ValueError): return []
    found = []
    def cb(h, l):
        q = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(q))
        if q.value == pid and u.IsWindowVisible(h):
            t = ctypes.create_unicode_buffer(200); u.GetWindowTextW(h, t, 200)
            if not t.value.startswith("OpenXR Simulator"): found.append(h)
        return True
    u.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)(cb), 0)
    return found


def key(name):
    vk, sc = VK[name]
    for h in windows():
        u.PostMessageW(h, 0x100, vk, (sc << 16) | 1); time.sleep(0.12); u.PostMessageW(h, 0x101, vk, (sc << 16) | 0xC0000001)
    time.sleep(0.7)


def menu():
    try:
        d = ue.get("/api/explorer/search?query=MainMenuWidget_BP_C%20/Engine/Transient&limit=5")
        return any(r["className"] == "MainMenuWidget_BP_C" for r in d["results"])
    except Exception: return False


def log_line_time(text, since):
    """the log's own clock (seconds of the day) of the first line with this text, or None"""
    with open(LOG, "r", errors="replace") as f:
        f.seek(since)
        for line in f:
            if text in line: h, m, s = line[12:24].split(":"); return int(h) * 3600 + int(m) * 60 + float(s)
    return None


def now_s():
    n = time.localtime(); return n.tm_hour * 3600 + n.tm_min * 60 + n.tm_sec + time.time() % 1


def log_has(text, since):
    with open(LOG, "r", errors="replace") as f:
        f.seek(since); return text in f.read()


t0 = time.time()
def say(s): print("%4.0f s  %s" % (time.time() - t0, s), flush=True)
while not menu():
    if time.time() - t0 > 240: say("no main menu"); sys.exit(1)
    key("enter"); time.sleep(8)
say("the main menu is up"); time.sleep(3)
key("down"); key("enter"); time.sleep(2)
for _ in range(4): key("down")
key("enter"); say("START GAME pressed")
since = os.path.getsize(LOG)
t1 = time.time(); began = False
if len(sys.argv) > 2 and sys.argv[1] == "late":
    LATE = float(sys.argv[2]); came = None
    while time.time() - t1 < 150 and came is None:
        time.sleep(0.25); came = log_line_time("loadscreen: the load screen came", since)
        if came is None and not windows(): say("the game is gone before the load screen"); sys.exit(2)
    if came is None: say("no load screen in 150 s"); sys.exit(1)
    while (now_s() - came) % 86400 < LATE: time.sleep(0.05)
    say("late key: Enter %.1f s after the load screen came" % ((now_s() - came) % 86400))
    for _ in range(40):
        key("enter")
        if log_has("cutscreen: cutscene began", since): began = True; say("the opening cutscene began"); break
        if not windows(): say("the game is gone (a crash?): stopped"); sys.exit(2)
while time.time() - t1 < 480:
    time.sleep(6)
    if not windows():   # 2026-12-26: after a crash this went on pressing Enter for 8 minutes, into the NEXT start of the game
        say("the game is gone (a crash?): stopped"); sys.exit(2)
    if not began:
        key("enter")
        if log_has("cutscreen: cutscene began", since): began = True; say("the opening cutscene began")
    elif log_has("cutscreen: cutscene ended", since): say("the cutscene ended: in play"); sys.exit(0)
say("the cutscene's end was not seen"); sys.exit(1)
