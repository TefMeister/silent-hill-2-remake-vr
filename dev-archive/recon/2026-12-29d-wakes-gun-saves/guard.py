"""guard.py [secs] : keeps James alive in an unattended look: his health is written back to 100 five times a second, with a line
whenever it had dropped. The game's own SHDebug god switches did nothing through the connector (2026-12-29: a woken mannequin
killed him in 18 s with "god" toggled). Stops by itself when the game is gone. [SH2-149]"""
import json, sys, time, urllib.request, mq
end = time.time() + (float(sys.argv[1]) if len(sys.argv) > 1 else 7200); h = None; j = None; miss = 0; n = 0
def setf(a, name, v):
    r = urllib.request.Request(mq.B + "explorer/field", data=json.dumps({"address": a, "fieldName": name, "value": v}).encode(), headers={"Content-Type": "application/json"})
    urllib.request.urlopen(r, timeout=4)
while time.time() < end:
    try:
        if n % 10 == 0:
            p = mq.james()
            if p != j: j = p; h = mq.field(j, "Health")["address"]; print(time.strftime("%H:%M:%S"), "guarding James", j, flush=True)
        v = mq.field(h, "HealthValue")
        if isinstance(v, (int, float)) and v < 100: setf(h, "HealthValue", 100.0); print(time.strftime("%H:%M:%S"), "health was %.0f: back to 100" % v, flush=True)
        miss = 0
    except Exception as e:
        miss += 1; h = None; j = None
        if miss > 150: print("the game does not answer any more: guard stops"); break
    n += 1; time.sleep(0.2)
