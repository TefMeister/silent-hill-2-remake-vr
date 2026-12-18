"""pause045.py: for SH2-045 with the game in play at the spot (repro045.py start): pause and unpause on command and
picture the eyes, so a setting can be tried against the mess a pause brings.

    python pause045.py STEP STEP ...
    STEP: pause | play | shot | wait=S | name=value (a console variable, then 4 s and a picture) | jpg=PATH"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "recon", "2026-12-09d-b065-load-screen"))
sys.path.insert(0, os.path.join(HERE, "..", "recon", "2026-12-09f-first-person"))
sys.path.insert(0, HERE)
import pressrun as p
import unpause
import eyeshot


def shot(tag):
    if not eyeshot.take():
        print("%-50s no picture" % tag, flush=True); return
    n = eyeshot.numbers()
    print("%-50s %-7s right eye loud %.0f %% (red %.0f green %.0f blue %.0f)" % (tag, eyeshot.verdict(n), n[1][4] * 100, n[1][1], n[1][2], n[1][3]), flush=True)


def pause(on):
    try:
        now = unpause.paused()
    except Exception:
        now = not on
    if on and not now:
        p.key("escape", 1.5)
    if not on and now:
        try:
            for a in unpause.menu(): p.ue.call(a, "ReturnToGame")
        except Exception:
            p.key("escape", 1.5)
    time.sleep(3)


if __name__ == "__main__":
    for s in sys.argv[1:]:
        if s == "pause": pause(True); shot("paused")
        elif s == "play": pause(False); shot("in play")
        elif s == "shot": shot("shot")
        elif s.startswith("wait="): time.sleep(float(s[5:])); shot(s)
        elif s.startswith("jpg="):
            eyeshot.take()
            from PIL import Image
            im = Image.open(eyeshot.BMP); im.thumbnail((1100, 600)); im.save(s[4:], quality=75); print("saved", s[4:], flush=True)
        else:
            name, value = s.split("=", 1)
            eyeshot.cvar(name, value); time.sleep(4); shot(s)
