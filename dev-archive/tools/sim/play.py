"""play.py <steps file> [cmd="tommy draw"]... [shot=<word>[+seconds]]... [out=<folder>] [all] -- Silent Hill 2 on the pretend
headset with VR Bench: ONE test from start to finish (2026-12-23). In this order:
  1. each cmd= is handed to the mod's dev file (sh2vr_newgun.txt), 1.5 s apart;
  2. robot.py plays the steps file;
  3. for each shot= a picture of the RIGHT eye that many seconds (0.6 without a number) after the robot said that word,
     saved as <steps name>-<word>.jpg in out= (the picture tool's left eye is broken: SH2-106). Leave 1.2 s between two;
  4. the robot's words and the mod's own log lines of the same time are printed as one list, in order of the clock.
`all` prints every line of the mod, else only the guns', hands' and trigger's. Read this header; do not run it with --help."""
import datetime, os, re, subprocess, sys, threading, time
HERE = os.path.dirname(os.path.abspath(__file__))
PROFILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
LOG, CMD = os.path.join(PROFILE, "log.txt"), os.path.join(PROFILE, "sh2vr_newgun.txt")
BMP = os.path.join(PROFILE, "sh2vr_eyeshot.bmp")
WANT = re.compile(r"newgun|fire:|tommy|sawnoff|revolver|holsters: (right|left|the|a )|twohand|ammo counter|ammo:|smooth:|reload:|rack:|pump|refused|"
                  r"took the slot|Exception|\[error\]|\[warning\]|trigger", re.I)
SKIP = re.compile(r"holsters: status|cost: ours|newgun: (warm|status|the game's:|ours:)|meleesound: report", re.I)
CMD_GAP_S, SHOT_DELAY_S = 1.5, 0.6


def picture(out, name, delay):
    time.sleep(delay)
    r = subprocess.run([sys.executable, os.path.join(HERE, "..", "eyeshot.py"), "--jpg", os.path.join(out, "_both.jpg")], capture_output=True, text=True)
    try:
        from PIL import Image
        im = Image.open(os.path.join(out, "_both.jpg")); w, h = im.size
        im.crop((w // 2, 0, w, h)).save(os.path.join(out, name + ".jpg"), quality=88); im.close()
        os.remove(os.path.join(out, "_both.jpg"))
    except Exception as e:
        print("picture %s failed: %s %s" % (name, e, (r.stdout or r.stderr).strip()[-120:]))


def main():
    steps, cmds, shots, out, everything = None, [], {}, os.getcwd(), False
    for a in sys.argv[1:]:
        if a.startswith("cmd="): cmds.append(a[4:])
        elif a.startswith("shot="):
            w, _, s = a[5:].partition("+"); shots[w] = float(s) if s else SHOT_DELAY_S
        elif a.startswith("out="): out = a[4:]
        elif a == "all": everything = True
        elif steps is None: steps = a
        else: sys.exit("not understood: " + a)
    if steps is None: sys.exit(__doc__)
    os.makedirs(out, exist_ok=True)
    pos, rows, threads, seen = os.path.getsize(LOG), [], [], {}
    for c in cmds:
        with open(CMD, "w") as f: f.write(c + "\n")
        rows.append((datetime.datetime.now(), ">>> " + c)); time.sleep(CMD_GAP_S)
    stem = os.path.splitext(os.path.basename(steps))[0]
    robot = subprocess.Popen([sys.executable, "-u", os.path.join(HERE, "robot.py"), steps], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for line in robot.stdout:
        now, word = datetime.datetime.now(), line.strip().split("  ")[-1]
        rows.append((now, "=== " + word))
        if word in shots:
            seen[word] = seen.get(word, 0) + 1
            name = "%s-%s%s" % (stem, word, "" if seen[word] == 1 else "-%d" % seen[word])
            t = threading.Thread(target=picture, args=(out, name, shots[word])); t.start(); threads.append(t)
    robot.wait(); time.sleep(0.5)
    for t in threads: t.join()
    with open(LOG, "rb") as f:
        f.seek(pos if os.path.getsize(LOG) >= pos else 0); text = f.read().decode("utf-8", "replace")
    for line in text.splitlines():
        m = re.match(r"\[(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{3})\]", line)
        if not m or SKIP.search(line) or not ("[sh2vr]" in line or "Exception" in line or "[lua]" in line.lower()): continue
        body = re.sub(r"^.*?\[sh2vr\] *", "", line) if "[sh2vr]" in line else line[26:]
        if everything or WANT.search(body): rows.append((datetime.datetime.strptime(m.group(1), "%Y-%m-%d %H:%M:%S.%f"), "    " + body[:330]))
    for t, s in sorted(rows, key=lambda r: r[0]): print(t.strftime("%H:%M:%S.") + "%03d" % (t.microsecond // 1000), s)
    missed = [w for w in shots if w not in seen]
    if missed: print("NO SUCH WORD in the steps, no picture:", ", ".join(missed))


main()
