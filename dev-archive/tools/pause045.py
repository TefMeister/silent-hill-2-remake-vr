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


REF_FILE = os.path.join(os.environ.get("TEMP", "."), "sh2-045-inplay-right-eye.json")   # kept between calls of this script
try:
    import json
    REF = json.load(open(REF_FILE)) if os.path.exists(REF_FILE) and time.time() - os.path.getmtime(REF_FILE) < 1200 else None
except Exception:
    REF = None   # the right eye in play, to compare the menu picture against


def shot(tag):
    if not eyeshot.take():
        print("%-50s no picture" % tag, flush=True); return
    global REF
    n = eyeshot.numbers()
    small = eyeshot.small_right()
    v = eyeshot.verdict(n)
    extra = ""
    if tag == "in play" and v == "clean":
        REF = small
        json.dump(REF, open(REF_FILE, "w"))
    elif REF is not None:
        d, share = eyeshot.differ(REF, small)
        extra = " | against the in-play picture: %.1f of 255, %.0f %% of the eye changed" % (d, share * 100)
        if v == "clean" and share > 0.05: v = "GHOST"
    print("%-46s %-7s loud %.0f %%%s" % (tag, v, n[1][4] * 100, extra), flush=True)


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
        elif s.startswith("off:") or s.startswith("on:"):   # a switch file of the mod's out of / back into the profile
            name = s.split(":", 1)[1]; f = os.path.join(eyeshot.PROFILE, name)
            if s.startswith("off:") and os.path.exists(f): os.replace(f, f + ".off")
            if s.startswith("on:") and os.path.exists(f + ".off"): os.replace(f + ".off", f)
            time.sleep(8); shot(s)
        elif s.startswith("jpg="):
            eyeshot.take()
            from PIL import Image
            im = Image.open(eyeshot.BMP); im.thumbnail((1100, 600)); im.save(s[4:], quality=75); print("saved", s[4:], flush=True)
        else:
            name, value = s.split("=", 1)
            eyeshot.cvar(name, value); time.sleep(4); shot(s)
