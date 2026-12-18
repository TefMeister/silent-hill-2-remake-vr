"""pause045.py: for SH2-045 with the game in play at the spot (repro045.py start): pause and unpause on command and
picture the eyes, so a setting can be tried against the mess a pause brings.

    python pause045.py STEP STEP ...
    STEP: pause | play | shot | wait=S | name=value (a console variable, then 4 s and a picture) | jpg=PATH
          | off:FILE / on:FILE (a switch file out / back) | set:FILE=VALUE / unset:FILE (a number into a switch file / as it was)"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "recon", "2026-12-09d-b065-load-screen"))
sys.path.insert(0, os.path.join(HERE, "..", "recon", "2026-12-09f-first-person"))
sys.path.insert(0, HERE)
import pressrun as p
import unpause
import eyeshot


RDG_PICTURES = 12000   # pictures per list asked of the mod (a few frames' worth)
SET_WAIT_S = 6.0   # after a switch file is written: the mod reads its files once a second, lightshare then wants 3 looks and refreshes 1 s later
REF_FILE =os.path.join(os.environ.get("TEMP", "."), "sh2-045-inplay-right-eye.json")   # kept between calls of this script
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
        elif s == "nudge":   # the picture size to full and back: found 2026-12-19, this opens the mess's window again (about 4 minutes), no restart needed
            eyeshot.cvar("r.ScreenPercentage", "100"); time.sleep(6); eyeshot.cvar("r.ScreenPercentage", "58"); time.sleep(4); shot(s)
        elif s in ("enginepause", "engineplay"):   # the engine's own pause switch, no menu involved
            p.ue.call(unpause.gs, "SetGamePaused", {"WorldContextObject": p.ue.pawn(), "bPaused": s == "enginepause"}); time.sleep(3); shot(s)
        elif s.startswith("menuvis="):   # the pause menu's own widget: 0 visible, 1 collapsed, 2 hidden (the pause itself untouched)
            for a in unpause.menu(): p.ue.call(a, "SetVisibility", {"InVisibility": int(s[8:])})
            time.sleep(3); shot(s)
        elif s.startswith("mesh:"):   # mesh:PART=0/1: one of James's own mesh parts hidden / shown (PART = the end of its name, e.g. CharacterMesh0)
            part, v = s[5:].split("=", 1)
            import urllib.parse
            d = p.ue.get("/api/explorer/object?address=%s" % p.ue.pawn())
            r = p.ue.get("/api/explorer/search?query=%s&limit=400" % urllib.parse.quote(d["fullName"].split(".")[-1] + "." + part))
            hit = [x["address"] for x in r["results"] if x["fullName"].endswith(part)]
            for a in hit: p.ue.call(a, "SetVisibility", {"bNewVisibility": v == "1", "bPropagateToChildren": True})
            time.sleep(3); shot("%s (%d part)" % (s, len(hit)))
        elif s.startswith("vr:"):   # vr:KEY=VALUE: one of the injector's own settings (e.g. vr:VR_GhostingFix=true)
            k, v = s[3:].split("=", 1)
            print("   injector:", k, v, str(p.ue.post("/api/vr/settings", {"key": k, "value": v}))[:80], flush=True)
            time.sleep(4); shot(s)
        elif s.startswith("rdg="):   # rdg=PATH: the mod's list of every picture the renderer makes in a frame (rdglist.cpp, b110), copied to PATH
            import shutil
            ask, out = os.path.join(eyeshot.PROFILE, "sh2vr_rdglist.txt"), os.path.join(eyeshot.PROFILE, "sh2vr_rdglist.tsv")
            before = os.path.getmtime(out) if os.path.exists(out) else 0
            for attempt in range(2):   # the first ask of a run only places the hook; the list needs the file saved again
                open(ask, "w").write("%d\n" % RDG_PICTURES); t = time.time()
                while time.time() - t < 8 and not (os.path.exists(out) and os.path.getmtime(out) > before): time.sleep(0.3)
                if os.path.exists(out) and os.path.getmtime(out) > before: break
            got = os.path.exists(out) and os.path.getmtime(out) > before
            if got: time.sleep(0.5); shutil.copy(out, s[4:])
            print("list saved to %s" % s[4:] if got else "no list came", flush=True)
        elif s.startswith("set:"):   # set:sh2vr_x.txt=VALUE: VALUE written into a switch file of the mod's (what was there is kept as .was045)
            name, value = s[4:].split("=", 1); f = os.path.join(eyeshot.PROFILE, name)
            if not os.path.exists(f + ".was045") and not os.path.exists(f + ".none045"):
                if os.path.exists(f): os.replace(f, f + ".was045")
                else: open(f + ".none045", "w").close()
            open(f, "w").write(value + "\n")
            time.sleep(SET_WAIT_S); shot(s)
        elif s.startswith("unset:"):   # unset:sh2vr_x.txt: the switch file as it was before the first set:
            f = os.path.join(eyeshot.PROFILE, s[6:])
            if os.path.exists(f + ".was045"): os.replace(f + ".was045", f)
            elif os.path.exists(f + ".none045"):
                os.remove(f + ".none045")
                if os.path.exists(f): os.remove(f)
            time.sleep(SET_WAIT_S); shot(s)
        elif s.startswith("jpg="):
            eyeshot.take()
            from PIL import Image
            im = Image.open(eyeshot.BMP); im.thumbnail((1100, 600)); im.save(s[4:], quality=75); print("saved", s[4:], flush=True)
        else:
            name, value = s.split("=", 1)
            eyeshot.cvar(name, value); time.sleep(4); shot(s)
