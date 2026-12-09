"""reload.py: from play, quit to the main menu and Continue again (a real load), by keys through the connector.
Pause (Escape), Down x4 to MAIN MENU, Enter, Left to YES, Enter; ~30 s; Enter on CONTINUE; ~45 s; Enter at PRESS ANY
BUTTON TO PLAY; 8 s. Waits on the player's pawn rather than on fixed times where it can."""
import os, sys, time
R = os.path.join(os.path.expanduser("~"), "github-backups", "silent-hill-2-remake-vr", "dev-archive", "recon")
sys.path.insert(0, os.path.join(R, "2026-12-03b-graded-bar"))
import ue


def key(k, wait=0.6):
    ue.post("/api/input/key", {"key": k, "eventType": "tap"}); time.sleep(wait)


def pawn():
    try: return ue.get("/api/player").get("pawn")
    except Exception: return None


def until(cond, limit):
    t0 = time.time()
    while time.time() - t0 < limit:
        if cond(): return True
        time.sleep(2.0)
    return False


key("escape", 1.5)
for _ in range(4): key("down", 0.4)
key("enter", 1.5); key("left", 0.6); key("enter", 1.0)
print("to the main menu:", "ok" if until(lambda: pawn() is None, 60) else "pawn still there", flush=True)
time.sleep(12.0)
key("enter", 2.0)            # CONTINUE
time.sleep(40.0)
key("enter", 2.0)            # PRESS ANY BUTTON TO PLAY
print("back in play:", "ok" if until(lambda: pawn() is not None, 60) else "no pawn", flush=True)
time.sleep(8.0)
