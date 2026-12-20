"""watch124.py OUTDIR (2026-12-20b, b124 on the pretend headset; lastwatch.py of 2026-12-19l, reworked).
The game must already be in play (James placed before the trigger, then walked into it by the caller).
 pre-NN.bmp : the mod's eye pictures every 0.5 s while walking, until the freeze (the last few = just before the cut)
 fz-0/1/2   : the simulator's own pictures during the freeze: head straight, head 46 deg left, head straight again
 end-NN.png : the simulator's pictures back to back from the end's 'black now' until 3.5 s after 'fading back in',
              with their mean brightness in end-bright.txt (black throughout = all low, then the fade-in rising)
Every [sh2vr] line goes to OUTDIR/log-run.txt; the run prints a timeline."""
import os, sys, time, shutil, subprocess, threading, json
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-19l-b122-lastframe"))
import simshot
from PIL import Image, ImageStat
PROF = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
LOG = os.path.join(PROF, "log.txt")
HEAD = os.path.join(os.environ.get("LOCALAPPDATA", ""), "OpenXR-Simulator", "head_pose_command.json")
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
t0 = time.time()
def say(s): print("%6.2f s  %s" % (time.time() - t0, s), flush=True)

def head(yaw_rad):  # radians, + = left (measured 2026-12-07)
    with open(HEAD, "w") as f: json.dump(dict(x=0.0, y=1.7, z=0.0, yaw=yaw_rad, pitch=0.0, roll=0.0), f)
    say("head yaw %.2f rad" % yaw_rad)

def bright(p):
    return ImageStat.Stat(Image.open(p).convert("L")).mean[0]

state = {"pinned": False, "end_black": None, "end_fade": None, "stop": False}

def eyeshot_loop():
    n = 0
    bmp = os.path.join(PROF, "sh2vr_eyeshot.bmp")
    while not state["pinned"] and not state["stop"]:
        before = os.path.getmtime(bmp) if os.path.exists(bmp) else 0
        with open(os.path.join(PROF, "sh2vr_eyeshot.txt"), "w") as f: f.write("1\n")
        for _ in range(150):
            time.sleep(0.01)
            if os.path.exists(bmp) and os.path.getmtime(bmp) != before:
                time.sleep(0.08)
                try:
                    shutil.copy(bmp, os.path.join(out, "pre-%02d.bmp" % (n % 8)))
                    with open(os.path.join(out, "pre-times.txt"), "a") as f: f.write("pre-%02d %.2f\n" % (n % 8, time.time() - t0))
                except OSError: pass
                n += 1; break
        time.sleep(0.4)

def freeze_shots():
    t = time.time()
    r = simshot.shoot(os.path.join(out, "fz-0-sim.png")); say("sim fz-0 (head straight) %.2f s after the pin, took %s" % (time.time() - t, r))
    head(0.8); time.sleep(0.03)
    r = simshot.shoot(os.path.join(out, "fz-1-sim.png")); say("sim fz-1 (head 46 deg left) %.2f s after the pin" % (time.time() - t))
    head(0.0); time.sleep(0.03)
    r = simshot.shoot(os.path.join(out, "fz-2-sim.png")); say("sim fz-2 (head straight again) %.2f s after the pin" % (time.time() - t))

def end_shots():
    n = 0; rows = []
    while True:
        p = os.path.join(out, "end-%02d.png" % n)
        r = simshot.shoot(p)
        tt = time.time() - state["end_black"]
        if r:
            b = bright(p); rows.append("end-%02d %.2f s after black now: brightness %.1f" % (n, tt, b)); say(rows[-1])
        n += 1
        if state["end_fade"] and time.time() - state["end_fade"] > 3.5: break
        if tt > 20 or n > 60: break
    with open(os.path.join(out, "end-bright.txt"), "w") as f: f.write("\n".join(rows) + "\n")
    state["stop"] = True

# SH2-083: the game's own HUD fade panel (GameplayFade_WidgetBP_C), read through the connector 10 times a second from
# the end's 'black now' until 4 s after the fade-in; with HIDE=1 in the environment it is collapsed at 'black now'.
import urllib.request
B = "http://127.0.0.1:8899"
def api_get(u): return json.load(urllib.request.urlopen(B + u, timeout=3))
def api_post(u, b):
    r = urllib.request.Request(B + u, data=json.dumps(b).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=3))
def fade_widget():
    r = api_get("/api/explorer/objects_by_class?className=/Script/SHProto.SHGameplayFadeWidget&limit=10")
    for o in r.get("results", []):
        if "/Engine/Transient" in o["fullName"]: return o["address"]
    return None
HIDE = os.environ.get("HIDE") == "1"
def fade_poll():
    a = fade_widget(); say("fade panel %s%s" % (a, ", HIDING it now" if HIDE else ""))
    if not a: return
    if HIDE: say("SetVisibility(Collapsed): %s" % str(api_post("/api/explorer/method", {"address": a, "methodName": "SetVisibility", "args": {"InVisibility": 1}}))[:120])
    rows = []
    while True:
        try:
            op = api_get("/api/explorer/field?address=%s&fieldName=RenderOpacity" % a).get("value")
            vi = (api_get("/api/explorer/field?address=%s&fieldName=Visibility" % a).get("value") or {}).get("value")
            col = api_post("/api/explorer/method", {"address": a, "methodName": "GetCurrentColor"}).get("result")
        except Exception as e: op, vi, col = "?", "?", str(e)[:60]
        rows.append("%.2f s after black now: opacity %s visibility %s colour %s" % (time.time() - state["end_black"], op, vi, json.dumps(col)))
        if state["end_fade"] and time.time() - state["end_fade"] > 4: break
        if time.time() - state["end_black"] > 20: break
        time.sleep(0.1)
    with open(os.path.join(out, "fade-panel.txt"), "w") as f: f.write("\n".join(rows) + "\n")
    say("fade panel log: %d rows" % len(rows))

pos = os.path.getsize(LOG)
threading.Thread(target=eyeshot_loop, daemon=True).start()
logf = open(os.path.join(out, "log-run.txt"), "w", encoding="utf-8")
played = False
while not state["stop"]:
    time.sleep(0.03)
    try:
        with open(LOG, "r", errors="replace", encoding="utf-8") as f:
            f.seek(pos); chunk = f.read(); pos = f.tell()
    except OSError: continue
    for line in chunk.splitlines():
        if "[sh2vr]" not in line and "rror" not in line and "xception" not in line: continue
        logf.write(line + "\n"); logf.flush()
        msg = line.split("[sh2vr] ")[-1]
        if "cut" in msg: say(msg[:260])
        if "cutfreeze: the view pinned" in msg and not state["pinned"]:
            state["pinned"] = True; threading.Thread(target=freeze_shots, daemon=True).start()
        if "the sequence plays on" in msg: played = True
        if played and "black now, held until the game lets go" in msg and state["end_black"] is None:
            state["end_black"] = time.time(); threading.Thread(target=end_shots, daemon=True).start()
            threading.Thread(target=fade_poll, daemon=True).start()
        if state["end_black"] and "fading back in" in msg and state["end_fade"] is None:
            state["end_fade"] = time.time()
    if int(time.time() * 33) % 66 == 0:
        g = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/NH"], capture_output=True, text=True).stdout
        if "SHProto" not in g: say("THE GAME IS GONE"); break
    if time.time() - t0 > 600: say("time out (10 min)"); break
time.sleep(1); say("done"); logf.close()
