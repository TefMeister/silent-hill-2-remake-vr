"""pressrun.py launch|reload WAIT_S: one load with WAIT_S seconds on the PRESS ANY BUTTON TO PLAY screen, then ONE Enter.
launch = start the game on the pretend headset (the mod's launcher, --sim --no-install), Enter through the warning to
the main menu, Enter on CONTINUE. reload = from play: pause, MAIN MENU, YES, then CONTINUE. Either way: wait for the
player's pawn, a picture of the press screen just before the press (pr-<tag>-press.png), ONE Enter, 15 s, then the
eyes (eyematch: ratio, left, right) and every lightfresh: line the log wrote since this load. Written for SH2-035, b065."""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(R, "2026-12-05-right-eye"))
sys.path.insert(0, os.path.join(R, "2026-12-09b-shared-map-live"))
sys.path.insert(0, os.path.join(R, "2026-12-03b-graded-bar"))
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/tools/sim"))
import quietkey
import ue
import eyematch as em
import vb_sim
LAUNCHER = os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/launcher/build/Release/SH2VR.exe")
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
EXE = "SHProto-Win64-Shipping.exe"


def running(name):
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + name, "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    return ('"%s"' % name).lower() in out.lower()


def key(k, wait=0.6):
    # 2026-12-25: posted to the game's window; the connector's key pulls the game to the front every time (Tefa works beside it)
    if k not in quietkey.VK or not quietkey.tap(k): ue.post("/api/input/key", {"key": k, "eventType": "tap"})
    time.sleep(wait)


def pawn():
    try: return ue.get("/api/player").get("pawn")
    except Exception: return None


def menu_up():
    try:
        r = ue.get("/api/explorer/search?query=MainMenuWidget_BP_C%20/Engine/Transient&limit=1")
        return bool(r.get("results") or r.get("objects"))
    except Exception: return False


def until(cond, limit, step=2.0):
    t0 = time.time()
    while time.time() - t0 < limit:
        if cond(): return True
        time.sleep(step)
    return False


def log_len():
    try: return os.path.getsize(LOG)
    except OSError: return 0


def log_from(pos):
    try:
        with open(LOG, "rb") as f: f.seek(pos); return f.read().decode("utf-8", "replace")
    except OSError: return ""


def shot(name):
    p = os.path.join(HERE, name + ".png"); vb_sim.screenshot(p); return p


def main(mode, wait_s, tag):
    if mode == "launch":
        subprocess.run([LAUNCHER, "play", "--sim", "--no-install"], capture_output=True, timeout=300)
        t0 = time.time()
        while time.time() - t0 < 240 and not menu_up():
            if not running(EXE): print("game gone before the menu"); return
            try: key("enter", 0.2)
            except Exception: pass
            time.sleep(6.0)
        print("main menu:", "up" if menu_up() else "NOT up", "after %.0f s" % (time.time() - t0), flush=True)
        time.sleep(10.0)
        pos = log_len()
        shot("pr-%s-menu" % tag)
        key("enter", 2.0)                       # CONTINUE
    else:
        pos = log_len()
        key("escape", 1.5)
        for _ in range(4): key("down", 0.4)
        key("enter", 1.5); key("left", 0.6); key("enter", 1.0)
        print("to the main menu:", "ok" if until(lambda: pawn() is None, 60) else "pawn still there", flush=True)
        time.sleep(12.0)
        key("enter", 2.0)                       # CONTINUE
    ok = until(lambda: pawn() is not None, 120, 1.0)
    tp = time.time()
    print("pawn:", "there" if ok else "NOT there", flush=True)
    time.sleep(max(0.0, wait_s - 3.0))
    shot("pr-%s-press" % tag)                   # look at it: the press prompt should still be up
    time.sleep(max(0.0, wait_s - (time.time() - tp)))
    key("enter", 0.5)
    print("pressed %.0f s after the pawn" % (time.time() - tp), flush=True)
    time.sleep(15.0)
    r = em.match("pr-%s" % tag)
    print("eyes: %.2f (left %.1f, right %.1f)" % r, flush=True)
    shot("pr-%s-play" % tag)
    for l in log_from(pos).splitlines():
        if "lightfresh:" in l or "lightshare:" in l: print("  " + l[:260])


if __name__ == "__main__":
    main(sys.argv[1], float(sys.argv[2]), sys.argv[3] if len(sys.argv) > 3 else sys.argv[1])
