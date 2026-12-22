"""lookat.py: aim the desk-bound REAL headset from a script (devturn, b151) and take both eyes' picture.

    python lookat.py YAW [MODE] [--jpg OUT.jpg] [--full OUT.png] [--wait S] [--gain G]
    python lookat.py off                 take sh2vr_turn.txt away (the view as the headset lies)

YAW = degrees the view is HELD turned from where the headset lies (+ = right). MODE 0 (default) = the turn is added to
the engine's view rotation before the injector adds the headset; 1 = on the injector's result (devturn.h).
--jpg: a small picture to look at; --full: the eye picture as the mod wrote it (half size, both eyes side by side).
Prints eyeshot's one line of numbers. The file stays until `off`: the view stays turned for whatever runs next.
"""
import os, shutil, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import eyeshot

TURN = os.path.join(eyeshot.PROFILE, "sh2vr_turn.txt")


def turn(yaw, mode=0, wait=1.5):
    if yaw is None:
        if os.path.exists(TURN): os.remove(TURN)
    else:
        with open(TURN, "w") as f: f.write("%g %d\n" % (yaw, mode))
    time.sleep(wait)   # devturn looks every half second; DLSS and the reflections need a moment to settle


def shot(jpg=None, full=None, gain=1.0):
    if not eyeshot.take(gain):
        print("no picture came (is the game in play?)"); return None
    nums = eyeshot.numbers()
    print(" | ".join("%s eye: red %.0f green %.0f blue %.0f" % (e, r, g, b) for e, r, g, b, _ in nums), flush=True)
    if full: shutil.copyfile(eyeshot.BMP, full) if full.lower().endswith(".bmp") else __import__("PIL.Image").Image.open(eyeshot.BMP).save(full)
    if jpg:
        from PIL import Image
        im = Image.open(eyeshot.BMP); im.thumbnail((1400, 800)); im.save(jpg, quality=80)
    return nums


if __name__ == "__main__":
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    pos = [x for i, x in enumerate(a) if not x.startswith("--") and (i == 0 or a[i - 1] not in ("--jpg", "--full", "--wait", "--gain"))]
    wait = float(opt("--wait", 1.5))
    if pos and pos[0] == "off":
        turn(None, wait=wait); print("the turn file is away")
    elif pos:
        turn(float(pos[0]), int(pos[1]) if len(pos) > 1 else 0, wait)
    if "--jpg" in a or "--full" in a or (pos and pos[0] != "off"):
        shot(opt("--jpg"), opt("--full"), float(opt("--gain", 1.0)))
