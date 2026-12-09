"""starts.py N: N starts of the game on the pretend headset with the installed plugin. Each: launch (the mod's launcher,
--sim --no-install), Enter at the warning until the main menu's widget exists, wait for the plugin's lightshare line,
read both eye records' map pointers, then the console quit; a crash = the process gone early, a crash reporter window,
or a new crash folder. One line per start."""
import glob, os, re, struct, subprocess, sys, time
LAUNCHER = os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/launcher/build/Release/SH2VR.exe")
P = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
LOG = os.path.join(P, "log.txt")
CRASH = os.path.expandvars(r"%LOCALAPPDATA%/SilentHill2/Saved/Crashes")
R = os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon")
sys.path.insert(0, os.path.join(R, "2026-12-03b-graded-bar"))
import ue
EXE = "SHProto-Win64-Shipping.exe"


def running(name):
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + name, "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    return ('"%s"' % name).lower() in out.lower()   # the CSV form: the table form cuts long names at 25 letters


def crashes():
    return set(glob.glob(os.path.join(CRASH, "*")))


def log_text():
    try:
        with open(LOG, "r", errors="replace") as f: return f.read()
    except OSError: return ""


def menu_up():
    try:
        r = ue.get("/api/explorer/search?query=MainMenuWidget_BP_C%20/Engine/Transient&limit=1")
        return bool(r.get("results") or r.get("objects"))
    except Exception: return False


def pointers():
    from ptrs_lib import pair
    return pair()


def one(i):
    before = crashes()
    subprocess.run([LAUNCHER, "play", "--sim", "--no-install"], capture_output=True, timeout=300)
    t0 = time.time(); state = "no menu"
    while time.time() - t0 < 240:
        if not running(EXE): state = "game gone"; break
        if running("CrashReportClient.exe"): state = "crash reporter"; break
        try: ue.post("/api/input/key", {"key": "enter", "eventType": "tap"})
        except Exception: pass
        time.sleep(6.0)
        if "lightshare: both eyes now read ONE" in log_text(): state = "shared"; break
    t_menu = time.time() - t0
    ptr = ""
    if state == "shared":
        time.sleep(5.0)
        try: ptr = pointers()
        except Exception as e: ptr = "pointer read failed: %s" % e
        if not running(EXE): state = "game gone after sharing"
    last = [l[12:200] for l in log_text().splitlines() if "lightshare:" in l][-1:] or ["(no lightshare line)"]
    try: ue.post("/api/console/command", {"command": "quit"})
    except Exception: pass
    t1 = time.time()
    while running(EXE) and time.time() - t1 < 60: time.sleep(2.0)
    new = crashes() - before
    print("start %2d: %-24s %5.0f s  %s | %s%s" % (i, state, t_menu, ptr, last[0],
          ("  NEW CRASH FOLDER " + ", ".join(os.path.basename(x) for x in new)) if new else ""), flush=True)
    for _ in range(30):
        if not running(EXE) and not running("CrashReportClient.exe"): break
        time.sleep(2.0)
    time.sleep(5.0)


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    for i in range(1, int(sys.argv[1]) + 1): one(i)
