"""shimwatch.py [minutes]: hands-free shimnow.py. A person plays; James stood still for 4 seconds = a low beep (hold still), the game's own finished
pictures are taken (shimnow.py, no sums), a high double beep = taken. The next one only after he has walked a metre or more. Each is numbered:
the person says afterwards which ones shimmered. Reads the mod's place line, once a second; touches nothing but the ask file. [ID SH2-082]"""
import math, os, re, subprocess, sys, time, winsound
HERE = os.path.dirname(os.path.abspath(__file__)); LOG = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "log.txt")
STILL_S, MOST = 4, 20


def places(lines):
    """(second of the day, x, y) of every place line in play"""
    out = []
    for l in lines:
        m = re.search(r" (\d\d):(\d\d):(\d\d)\.\d+\].*place: James at (-?\d+) (-?\d+) (-?\d+);", l)
        if m and m.group(4, 5, 6) != ("0", "0", "0"): h, mi, s, x, y, _ = map(int, m.groups()); out.append((h * 3600 + mi * 60 + s, x, y))
    return out


def wants(p, last):
    """stood still for STILL_S seconds, and a metre or more from where the last one was taken"""
    if not p: return False
    now, x, y = p[-1]; near = [q for q in p if now - q[0] <= STILL_S]
    return now - p[0][0] >= STILL_S and len(near) >= STILL_S and all(math.hypot(q[1] - x, q[2] - y) < 8 for q in near) and (last is None or math.hypot(last[0] - x, last[1] - y) >= 100)


if __name__ == "__main__":
    end, last, n, age = time.time() + 60 * float(sys.argv[1] if len(sys.argv) > 1 else 60), None, 0, 0; tag = time.strftime("%H%M")
    while time.time() < end and n < MOST:
        time.sleep(1.0)
        try: age = time.time() - os.path.getmtime(LOG); p = places(open(LOG, "rb").read()[-60000:].decode("utf-8", "replace").splitlines())
        except OSError: continue
        if age > 5 or not wants(p, last): continue
        n += 1; last = p[-1][1:]; winsound.Beep(400, 250); print("%s number %d at %d %d" % (time.strftime("%H:%M:%S"), n, *last), flush=True)
        r = subprocess.run([sys.executable, os.path.join(HERE, "shimnow.py"), "%s-%d" % (tag, n), "later"], capture_output=True, text=True)
        good = "TAKEN" in r.stdout; [winsound.Beep(1200 if good else 200, 150) for _ in range(2)]; print("   ", r.stdout.strip().replace("\n", " | ") if good else "FAILED: " + (r.stdout + r.stderr)[-300:], flush=True)
