"""cvar_ab.py -- A/B/A on engine settings while the game runs in VR (the optimiser, 2026-11-10).

    python cvar_ab.py "label: name=value name=value" ["label2: ..."] ...

For each test: the frame time as it is (A), the settings written to the profile's sh2vr_devcvars.txt (the plugin applies
them and logs each value before -> after), the frame time with them (B), the old values written back, the frame time again
(A2). Frame time = the plugin's heartbeat, the average of three 5 s readings after a settle. Prints one line per test.
A setting the build does not have is said. The game must be in gameplay, standing still, with the b004+ plugin.
What stood in sh2vr_devcvars.txt stays in force through the test and is put back byte for byte at the end, also when
the test is broken off (F-304: this used to write the file over and then delete it).
"""
import os
import re
import sys
import time

PROFILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
LOG = os.path.join(PROFILE, "log.txt")
FILE = os.path.join(PROFILE, "sh2vr_devcvars.txt")
SETTLE_S = 6
READINGS = 3


def log_from(mark):
    with open(LOG, "rb") as f:
        f.seek(mark)
        return f.read().decode("utf-8", "replace")


def frame_ms():
    time.sleep(SETTLE_S)
    mark = os.path.getsize(LOG)
    vals = []
    t0 = time.time()
    while len(vals) < READINGS and time.time() - t0 < 60:
        time.sleep(1)
        vals = [float(x) for x in re.findall(r"sh2vr\] alive: frame \d+, ([0-9.]+) ms avg, headset on", log_from(mark))]
    return sum(vals[:READINGS]) / max(1, len(vals[:READINGS])) if vals else float("nan")


def own_lines():
    """the file as it stood before the test (bytes), or None when there was none"""
    try:
        with open(FILE, "rb") as f:
            return f.read()
    except FileNotFoundError:
        return None


def with_lines(own, settings):
    """the file's own lines, then the test's: the plugin takes them in order, so the last one counts"""
    text = own or b""
    if text and not text.endswith(b"\n"):
        text += b"\n"
    text += ("# written by cvar_ab.py %s, gone again when it ends\n" % time.strftime("%H:%M:%S")).encode("ascii")
    return text + "".join(f"{k} {v}\n" for k, v in settings.items()).encode("ascii")


def put_back(own):
    if own is None:
        try:
            os.remove(FILE)
        except OSError:
            pass
        return
    with open(FILE, "wb") as f:
        f.write(own)


def apply(own, settings):
    """write the file, wait for the plugin's lines; {name: value before} of the test's settings and the names it did not find"""
    mark = os.path.getsize(LOG)
    with open(FILE, "wb") as f:
        f.write(with_lines(own, settings))
    t0 = time.time()
    text = ""
    while "devcvars: file read" not in text and time.time() - t0 < 10:
        time.sleep(0.5)
        text = log_from(mark)
    before = {}
    for name, was in re.findall(r"devcvars: (\S+) (\S+) -> \S+", text):
        if name in settings:
            before[name] = was   # a name that also stands in the file's own lines: the last line's "before" is the value in force
    missing = re.findall(r"devcvars: (\S+) is not in this build", text)
    return before, missing


def main():
    own = own_lines()
    try:
        run(own)
    finally:
        put_back(own)


def run(own):
    for spec in sys.argv[1:]:
        label, _, rest = spec.partition(":")
        settings = dict(p.split("=", 1) for p in rest.split())
        a = frame_ms()
        before, missing = apply(own, settings)
        b = frame_ms()
        apply(own, before)
        a2 = frame_ms()
        base = (a + a2) / 2
        note = f" | NOT IN THIS BUILD: {' '.join(missing)}" if missing else ""
        was = " ".join(f"{k}={v}" for k, v in before.items())
        print(f"{label.strip():34s} A {a:5.2f}  B {b:5.2f}  A2 {a2:5.2f}  change {b - base:+6.2f} ms ({(b - base) / base * 100:+5.1f} %) | was: {was}{note}", flush=True)


if __name__ == "__main__":
    main()
