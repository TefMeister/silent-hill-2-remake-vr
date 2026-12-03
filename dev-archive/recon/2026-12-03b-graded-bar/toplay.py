"""toplay.py: from a freshly started game (the launcher's play --sim --no-install) into play, by the connector and Enter
   keys posted to the game's window (no focus taken). Steps as KNOWN.md, 2026-11-21: Enter at the warning until the main
   menu widget exists, ContinueGame on it, wait for the play pawn, Enter at PRESS ANY BUTTON TO PLAY, then make sure the
   game is not paused. Prints what it did; exit 1 when play was not reached in 6 minutes."""
import subprocess, sys, time, os, ctypes, ctypes.wintypes as w
import ue

u = ctypes.windll.user32
EXE = "SHProto-Win64-Shipping.exe"


def pid():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + EXE, "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    try: return int(out.split(",")[1].strip('"'))
    except (IndexError, ValueError): return None


def enter():
    p = pid(); found = []
    if p is None: return 0
    def cb(h, l):
        q = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(q))
        if q.value == p and u.IsWindowVisible(h):
            t = ctypes.create_unicode_buffer(200); u.GetWindowTextW(h, t, 200)
            if not t.value.startswith("OpenXR Simulator"): found.append(h)
        return True
    u.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)(cb), 0)
    for h in found:
        u.PostMessageW(h, 0x100, 13, 0x001C0001); time.sleep(0.12); u.PostMessageW(h, 0x101, 13, 0xC01C0001)
    return len(found)


def pawn_class():
    try: return (ue.get("/api/player").get("pawn") or {}).get("class") or ""
    except Exception: return None


def menu():
    try:
        d = ue.get("/api/explorer/search?query=MainMenuWidget_BP_C%20/Engine/Transient&limit=5")
        for r in d["results"]:
            if r["className"] == "MainMenuWidget_BP_C": return r["address"]
    except Exception: pass


t0 = time.time(); said = ""
def say(s):
    global said
    if s != said: print("%4.0f s  %s" % (time.time() - t0, s), flush=True); said = s

continued = False; last_enter = 0.0; in_play_since = None
while time.time() - t0 < 360:
    if pid() is None: say("the game is not running"); time.sleep(2); continue
    pc = pawn_class()
    if pc is None: say("the connector does not answer yet"); time.sleep(3); continue
    if "SHCharacterPlay" in pc:
        if in_play_since is None: in_play_since = time.time(); say("the play pawn is there")
        if time.time() - in_play_since > 12 and time.time() - last_enter > 12 and time.time() - in_play_since < 40:
            enter(); last_enter = time.time(); say("Enter at PRESS ANY BUTTON TO PLAY")
        if time.time() - in_play_since >= 40:
            r = subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "unpause.py")], capture_output=True, text=True).stdout.strip()
            say("in play; " + r); sys.exit(0)
        time.sleep(2); continue
    m = menu()
    if m and not continued:
        ue.call(m, "ContinueGame", {"Movie": None, "NonSkippableLen": 0}); continued = True; say("ContinueGame on the main menu"); time.sleep(5); continue
    if not continued and time.time() - last_enter > 10:
        n = enter(); last_enter = time.time(); say("Enter at the warning (%d window)" % n)
    time.sleep(2)
say("play NOT reached"); sys.exit(1)
