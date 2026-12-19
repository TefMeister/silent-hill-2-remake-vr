"""lastwatch.py (2026-12-19l, b122's last-frame freeze; cutwatch.py of 2026-12-19k plus the head turns):
 fz-0   : 0.05 s after 'cutfreeze: the view pinned' (head straight ahead)
 fz-1   : the head then turned 0.8 rad (46 deg) LEFT, a picture 0.2 s after the pin
 fz-2   : the head turned 0.8 rad RIGHT, 0.4 s after the pin; head straight again at 1.2 s
cutwatch.py OUTDIR [SKIPKEY HOLD_S DELAY_S]: runs newgame.py (menus by posted keys, no connector in the cutscene),
watches the mod's log and asks the mod for eye pictures (sh2vr_eyeshot.txt rewritten) at fixed moments:
 cut-black   : right after the first 'BLACK NOW' (camera cut)
 cut-frozen  : after 'the sequence frozen'
 cut-in-0/1/2: 0.3 s, 1.5 s, 4 s after 'the sequence plays on'
 end-in-0/1  : 0.3 s and 2 s after the second 'the switch is done, fading back in'
With a SKIPKEY, the key is held (PostMessage down, repeats, up) DELAY_S after 'the sequence plays on'.
Copies every picture to OUTDIR and every new log line to OUTDIR/log-run.txt."""
import os, sys, time, shutil, subprocess, threading, ctypes
PROF = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
LOG = os.path.join(PROF, "log.txt")
NEWGAME = os.path.expanduser(r"~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-04b-flashlight-menu/newgame.py")
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
skipkey = sys.argv[2] if len(sys.argv) > 2 else None
hold_s = float(sys.argv[3]) if len(sys.argv) > 3 else 3.0
delay_s = float(sys.argv[4]) if len(sys.argv) > 4 else 20.0
t0 = time.time()
def say(s): print("%5.1f s  %s" % (time.time() - t0, s), flush=True)

shots = []
def shot(name):
    bmp = os.path.join(PROF, "sh2vr_eyeshot.bmp")
    before = os.path.getmtime(bmp) if os.path.exists(bmp) else 0
    with open(os.path.join(PROF, "sh2vr_eyeshot.txt"), "w") as f: f.write("1\n")
    for _ in range(40):
        time.sleep(0.1)
        if os.path.exists(bmp) and os.path.getmtime(bmp) != before:
            time.sleep(0.3); shutil.copy(bmp, os.path.join(out, name + ".bmp")); say("picture " + name); return
    say("picture " + name + " NOT saved")

def later(delay, name): threading.Timer(delay, shot, args=(name,)).start()

import json
HEAD = os.path.join(os.environ.get("LOCALAPPDATA", ""), "OpenXR-Simulator", "head_pose_command.json")
def head(yaw_rad):  # yaw in radians, + = left (measured 2026-12-07)
    with open(HEAD, "w") as f: json.dump(dict(x=0.0, y=1.7, z=0.0, yaw=yaw_rad, pitch=0.0, roll=0.0), f)
    say("head yaw %.2f rad" % yaw_rad)

def qshot(name):  # quick: no 0.3 s settle wait, the copy is made 0.08 s after the picture changed
    bmp = os.path.join(PROF, "sh2vr_eyeshot.bmp")
    before = os.path.getmtime(bmp) if os.path.exists(bmp) else 0
    with open(os.path.join(PROF, "sh2vr_eyeshot.txt"), "w") as f: f.write("1\n")
    for _ in range(100):
        time.sleep(0.01)
        if os.path.exists(bmp) and os.path.getmtime(bmp) != before:
            time.sleep(0.08); shutil.copy(bmp, os.path.join(out, name + ".bmp")); say("picture " + name); return
    say("picture " + name + " NOT saved")

def freeze_shots():   # b123 run: the simulator's own pictures (the mod's eyeshot waits on the paused game's tick)
    import simshot
    t = time.time()
    r0 = simshot.shoot(os.path.join(out, "fz-0-sim.png")); say("sim picture fz-0 (head straight) %s s" % r0); head(0.8)
    time.sleep(0.03)
    r1 = simshot.shoot(os.path.join(out, "fz-1-sim.png")); say("sim picture fz-1 (head 46 deg left) %s s, %.2f s after the pin" % (r1, time.time() - t))
    time.sleep(max(0, 1.5 - (time.time() - t))); head(0.0)

VK = {"space": (0x20, 0x39), "enter": (13, 0x1C), "escape": (0x1B, 0x01), "e": (0x45, 0x12), "f": (0x46, 0x21), "back": (0x08, 0x0E)}
def hold(key, secs):
    sys.path.insert(0, os.path.dirname(NEWGAME))
    import importlib.util
    u = ctypes.windll.user32
    spec = importlib.util.spec_from_file_location("ng_win", NEWGAME)
    # newgame.py runs its route at import; take its window finder by hand instead
    import ctypes.wintypes as w
    out_ = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    pid = int(out_.split(",")[1].strip('"'))
    hs = []
    def cb(h, l):
        q = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(q))
        if q.value == pid and u.IsWindowVisible(h): hs.append(h)
        return True
    u.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)(cb), 0)
    vk, sc = VK[key]
    say("holding %s for %.1f s (%d windows)" % (key, secs, len(hs)))
    for h in hs: u.PostMessageW(h, 0x100, vk, (sc << 16) | 1)
    end = time.time() + secs
    while time.time() < end:
        time.sleep(0.05)
        for h in hs: u.PostMessageW(h, 0x100, vk, (sc << 16) | 0x40000001)
    for h in hs: u.PostMessageW(h, 0x101, vk, (sc << 16) | 0xC0000001)
    say("released " + key)

pos = os.path.getsize(LOG)
NO_NG = os.environ.get("LW_NO_NEWGAME") == "1"   # 1 = the game is already in play; just watch (walk-in cutscenes)
ng = None if NO_NG else subprocess.Popen([sys.executable, NEWGAME], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
if ng: threading.Thread(target=lambda: [say("newgame: " + l.rstrip()) for l in ng.stdout], daemon=True).start()
logf = open(os.path.join(out, "log-run.txt"), "w", encoding="utf-8")
pinned = [False]; skipped = [False]; black = frozen = played = 0; ends = 0; done_at = None
while True:
    time.sleep(0.05)
    try:
        with open(LOG, "r", errors="replace", encoding="utf-8") as f:
            f.seek(pos); chunk = f.read(); pos = f.tell()
    except OSError: continue
    for line in chunk.splitlines():
        if "[sh2vr]" not in line and "rror" not in line and "xception" not in line: continue
        logf.write(line + "\n"); logf.flush()
        if "cutevent" in line or "cutscreen" in line or "cutfreeze" in line: say(line.split("[sh2vr] ")[-1][:220])
        if "cutfreeze: the view pinned" in line and not pinned[0]: pinned[0] = True; threading.Timer(0.0, freeze_shots).start()
        if "BLACK NOW" in line and black == 0: black = 1; later(0.05, "cut-black")
        if "sequence frozen" in line and frozen == 0: frozen = 1; later(0.3, "cut-frozen")
        if "the sequence plays on" in line and played == 0:
            played = 1; later(0.3, "cut-in-0"); later(1.5, "cut-in-1"); later(4.0, "cut-in-2")
            if skipkey:
                def tries():
                    for k in skipkey.split(","):
                        if skipped[0]: return
                        hold(k, hold_s); time.sleep(4)
                threading.Timer(delay_s, tries).start()
        if ("stop (" in line or "skip's fade-out" in line) and played: skipped[0] = True
        if "the switch is done, fading back in" in line:
            ends += 1
            if ends == (1 if NO_NG else 2) and pinned[0] or ends == 2: later(0.3, "end-in-0"); later(2.0, "end-in-1"); done_at = time.time()
    if int(time.time() * 20) % 40 == 0:
        gone = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/NH"], capture_output=True, text=True).stdout
        if "SHProto" not in gone: say("THE GAME IS GONE"); break
    if done_at and time.time() - done_at > 6 and (ng is None or ng.poll() is not None): say("done"); break
    if time.time() - t0 > 720: say("time out (12 min)"); break
logf.close()
