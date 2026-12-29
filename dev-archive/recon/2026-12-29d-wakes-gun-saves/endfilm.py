"""endfilm.py <label> <try> [<try> ...] : the radio cutscene's END filmed, one recording for all tries, a picture sheet of every frame round each. [SH2-092, SH2-197]
a try = "nofade" (no black of ours at all: the raw switch), "cut" (the scene stopped dead at 3 s, no black ahead of it, as a skip does), "default", or "lead,hold,in" in seconds (the small file sh2vr_cuttune.txt), then optional ":<head yaw>".
Each try: the scene played by its own Activate, jumped to 33.2 of 37 s, let end; the log gives stop / switch / fade times and what the pack kept.
From first-encounter-autosave-a. The film is a working video (obs-rec.py): taken off after the sheets are made. endfilm.py sheets <clip> <times.json> makes them again."""
import json, os, re, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); os.chdir(HERE)
OBS = os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/obs-rec.py")
PROF = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
TUNE, NOFADE = os.path.join(PROF, "sh2vr_cuttune.txt"), os.path.join(PROF, "sh2vr_nofade.txt")
OUT = "D:/claude video game stuff/sh2-cutscene-end/"; os.makedirs(OUT, exist_ok=True)


def obs(*w):
    r = subprocess.run([sys.executable, OBS, *w], capture_output=True, text=True); return (r.stdout + r.stderr).strip()


def clock(line):   # a log line's own time, in seconds of the epoch
    d = re.search(r"\[(\d{4}-\d\d-\d\d) (\d\d:\d\d:\d\d)\.(\d+)\]", line); return time.mktime(time.strptime(d[1] + " " + d[2], "%Y-%m-%d %H:%M:%S")) + float("0." + d[3])


def frames(clip, at, secs, w=320):   # raw frames from `at` seconds into the clip
    import numpy as np
    info = json.loads(subprocess.run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height", "-of", "json", clip], capture_output=True, text=True).stdout)["streams"][0]
    h = int(w * info["height"] / info["width"]) // 2 * 2
    raw = subprocess.run(["ffmpeg", "-v", "error", "-ss", "%.3f" % at, "-t", "%.3f" % secs, "-i", clip, "-vf", "fps=60,scale=%d:%d" % (w, h), "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True).stdout
    n = len(raw) // (w * h * 3); return np.frombuffer(raw[:n * w * h * 3], np.uint8).reshape(n, h, w, 3)


def sheet(clip, t0, stop, name, before=0.35, after=1.5, step=2):
    from PIL import Image, ImageDraw
    f = frames(clip, stop - t0 - before, before + after); keep = list(range(0, len(f), step)); c = 8; h, w = f.shape[1:3]
    s = Image.new("RGB", (c * w, ((len(keep) + c - 1) // c) * h))
    for i, k in enumerate(keep):
        im = Image.fromarray((255 * (f[k] / 255.0) ** 0.6).astype("uint8")); ImageDraw.Draw(im).text((4, 4), "%+.2f" % (k / 60 - before), fill=(255, 255, 0)); s.paste(im, ((i % c) * w, (i // c) * h))
    s.save(OUT + name + ".jpg", quality=85)
    m = f.reshape(len(f), -1).mean(1); return " ".join("%.0f" % v for v in m[::3]) + ("" if name.endswith("-start") else "\n      " + verdict(m, before))


def verdict(m, before):   # flat picture -> down to black -> up into play, nothing else in between
    flat = float(sum(m[:12]) / 12); dark = [k for k, v in enumerate(m) if v < 0.7]
    if not dark: return "NO BLACK at all"
    a, b = dark[0], dark[-1]; stuck = [k for k in range(a) if m[k] > flat * 1.3]; holes = [k for k in range(a, b) if m[k] >= 0.7]
    full = next((k for k in range(b, len(m)) if m[k] > 0.9 * m[-1]), len(m))
    return "%s: black %.2f s, then clear after %.2f s more%s%s" % ("CLEAN" if not stuck and not holes else "FAIL", (b - a + 1) / 60, (full - b) / 60, ", a stuck picture before the black %.2f s" % (len(stuck) / 60) if stuck else "", ", %d lit frames inside the black" % len(holes) if holes else "")


if __name__ == "__main__":
    if sys.argv[1] == "sheets":
        for name, t0, stop in json.load(open(sys.argv[3])): print(name, sheet(sys.argv[2], t0, stop, name))
        sys.exit()
    import mq, radio as r, trial as t
    def since(m, word): return [l for l in open(t.LOG, "rb").read()[m:].decode("utf-8", "replace").split("\n") if word in l]
    label, tries = sys.argv[1], sys.argv[2:]
    a = r.player(); sp = mq.field(mq.field(a, "LevelSequenceActor")["address"], "SequencePlayer")["address"]
    said = obs("start", "SHProto-Win64-Shipping.exe", label, "--game", "silent-hill-2-remake-vr", "--fps", "60"); t0 = time.time(); print(said.splitlines()[-1:]); time.sleep(1.5); marks = []
    try:
        for i, q in enumerate(tries):
            what, _, yaw = q.partition(":"); yaw = float(yaw or 0)
            for p in (TUNE, NOFADE):
                if os.path.exists(p): os.remove(p)
            if what == "nofade": open(NOFADE, "w").close()
            elif what not in ("default", "cut"): open(TUNE, "w").write("lead=%s hold=%s in=%s" % tuple(what.split(",")))
            r.setf(a, "bPlayOnlyOnce", False); r.setf(a, "bPlayedOnce", False); t.raw_head(yaw); m = t.mark(); time.sleep(0.4)
            before = r.yaw(mq.james()); ok = mq.call(a, "Activate"); time.sleep(3.0); mq.call(sp, "GoToEndAndStop") if what == "cut" else mq.call(sp, "JumpToSeconds", {"TimeInSeconds": 34.6}); e = time.time() + 9; stop = None
            while time.time() < e and stop is None:
                time.sleep(0.1); stop = next((clock(l) for l in since(m, "cutevent") if ", stop (" in l), None)
            time.sleep(2.6); j = mq.james(); el = mq.loc(r.enemy()); me = mq.loc(j)
            print("== try %d: %s, head %.0f: James %.0f before, %.0f after (enemy at %.0f)" % (i, what, yaw, before, r.yaw(j), r.bearing(me, el)))
            for l in since(m, "sh2vr]"):
                if any(w in l for w in ("the switch is done", "flat screen going off", "after the cutscene", "left in the cutscene", "numbers from the file", "the start: the game")) or ", stop (" in l:
                    print("   %+.3f" % (clock(l) - stop) if stop else "   ?", l[l.find("sh2vr]") + 7:][:200])
            if stop: marks.append(["%s-%d-%s" % (label, i, what.replace(",", "_")), stop])
            play = next((clock(l) for l in since(m, "cutevent") if ", play (" in l), None)
            if play: marks.append(["%s-%d-start" % (label, i), play])
    finally:
        for p in (TUNE, NOFADE):
            if os.path.exists(p): os.remove(p)
        t.raw_head(0.0); said = obs("stop"); clips = re.findall(r"([A-Za-z]:[^\n]*?\.mp4)", said); print(clips or said)
    sec = [c for c in clips if "_second_" in c] or clips
    for c in clips:   # the recording's own begin: its end time in the file system minus its length
        ln = float(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", c], capture_output=True, text=True).stdout.strip()); beg = os.path.getmtime(c) - ln; print(os.path.basename(c), "%.2f s long, began %+.2f s after the start call" % (ln, beg - t0))
        if c == sec[0]:
            json.dump([[n, beg, s] for n, s in marks], open(OUT + label + ".json", "w"))
            for n, s in marks: print(n, "brightness every 0.05 s from -0.35:", sheet(c, beg, s, n, *((0.1, 3.0, 3) if n.endswith("-start") else ())))
