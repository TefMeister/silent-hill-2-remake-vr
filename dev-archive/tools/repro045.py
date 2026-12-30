"""repro045.py: bring up the right eye's colour mess of SH2-045 on the REAL headset with nobody wearing it, then try
settings against it, one line of numbers per step (eyeshot.py).

    python repro045.py [--keep] STEP STEP ...

How the mess is brought up (found 2026-12-18, n=3 of 3): start, load the newest save within a few seconds of the main
menu's change to the DLSS size ("too quick"), put James on the spot a metre before the gap in the wall of the first
room (-8404, 30819). A pause does NOT bring it up with the headset lying still.

A STEP is `name=value` (a console variable through the connector, then a 4 s wait and a picture), `wait=S`,
`shot` (a picture), or `jpg=PATH` (a picture saved small). Without --keep a running game is closed first (its own window)."""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.join(HERE, "..", "recon")
sys.path.insert(0, os.path.join(RECON, "2026-12-09d-b065-load-screen"))
sys.path.insert(0, HERE)
import pressrun as p
import eyeshot

SPOT = (-8404, 30819)
MENU_WAIT = 5.0   # seconds at the main menu after its size change before the save is loaded (--menuwait S)


def line(tag):
    if not eyeshot.take():
        print(tag, "| no picture", flush=True); return None
    n = eyeshot.numbers()
    v = eyeshot.verdict(n)
    print("%-52s | %-7s | right eye red %.0f green %.0f blue %.0f loud %.0f %% (left loud %.0f %%)" % (tag, v, n[1][1], n[1][2], n[1][3], n[1][4] * 100, n[0][4] * 100), flush=True)
    return v


def start():
    if p.running(p.EXE):
        subprocess.run(["powershell", "-NoProfile", "-Command",
                        "$p=Get-Process SHProto-Win64-Shipping -ErrorAction SilentlyContinue; if($p){$p.CloseMainWindow()|Out-Null; if(-not $p.WaitForExit(25000)){Stop-Process -Id $p.Id -Force}}"])
        time.sleep(4)
    if os.path.exists(eyeshot.ASK): os.remove(eyeshot.ASK)   # as in the three starts that showed the mess: the picture tool asked for only once in play
    first = os.path.join(RECON, "2026-12-09f-first-person")
    subprocess.run([sys.executable, os.path.join(first, "launch.py")], cwd=first)
    p.until(lambda: "r.ScreenPercentage 58" in p.log_from(0) or "put r.ScreenPercentage back" in p.log_from(0), 200, 1.0)   # b217 on puts its own size back at once, so 58 may never show
    time.sleep(MENU_WAIT); p.key("enter", 0.5)
    subprocess.run([sys.executable, os.path.join(first, "inplay.py")], cwd=first)
    time.sleep(2)
    import json, urllib.request
    urllib.request.urlopen(urllib.request.Request("http://127.0.0.1:%d/api/player/position" % eyeshot.PORT, method="POST",
                           data=json.dumps({"x": SPOT[0], "y": SPOT[1]}).encode(), headers={"Content-Type": "application/json"}), timeout=5).read()
    time.sleep(6)


if __name__ == "__main__":
    args = sys.argv[1:]
    if "--menuwait" in args:
        i = args.index("--menuwait"); MENU_WAIT = float(args[i + 1]); del args[i:i + 2]
    steps = [a for a in args if a != "--keep"]
    if "--keep" not in sys.argv:
        start()
    line("at the spot")
    for s in steps:
        if s == "shot":
            line("shot")
        elif s.startswith("wait="):
            time.sleep(float(s[5:])); line(s)
        elif s.startswith("jpg="):
            eyeshot.take()
            from PIL import Image
            im = Image.open(eyeshot.BMP); im.thumbnail((1100, 600)); im.save(s[4:], quality=75); print("saved", s[4:], flush=True)
        else:
            name, value = s.split("=", 1)
            eyeshot.cvar(name, value); time.sleep(4); line(s)
