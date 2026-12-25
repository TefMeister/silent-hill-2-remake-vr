"""walkwatch.py <seconds> -- where James stands, ten times a second: prints the clock and his speed (cm/s) over each half second.
Read-only, beside a robot run (SH2-037). 2026-12-25. Do not run it with --help."""
import json, sys, time, urllib.request
B = "http://127.0.0.1:8899/api/"
PAWN = json.load(urllib.request.urlopen(B + "player", timeout=5))["pawn"]["address"]


def loc():
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": PAWN, "methodName": "K2_GetActorLocation", "args": {}}).encode(), headers={"Content-Type": "application/json"})
    q = json.load(urllib.request.urlopen(r, timeout=5))["result"]
    q = {k.lower(): v for k, v in q.items()}
    return q["x"], q["y"], q["z"]


t0 = time.time(); last, lt = loc(), t0
while time.time() - t0 < float(sys.argv[1]):
    time.sleep(0.5); a, t = loc(), time.time()
    v = sum((x - y) ** 2 for x, y in zip(a[:2], last[:2])) ** .5 / (t - lt)
    print(time.strftime("%H:%M:%S", time.localtime(lt)) + ".%03d  %5.0f cm/s" % (lt % 1 * 1000, v), flush=True); last, lt = a, t
