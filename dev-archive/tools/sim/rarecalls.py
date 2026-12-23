"""rarecalls.py <seconds> <out file> -- which of the game's functions are called now and then (not every frame), with the clock time.
Beside play.py, to find who starts something by itself (2026-12-23: the game's pistol drawn again after one of our guns was put
away). Start the connector's call recorder first (process_event start) and stop it afterwards: it costs frame time.
Reads the recorder's list of latest calls in a tight loop and writes a line each time a function called under RARE times in all
is called again; the combat state (GetCombatInputMode) gets a line at every change. Read-only."""
import datetime, json, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"
RARE = 400


def get(path, **q):
    return json.load(urllib.request.urlopen(B + path + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=5))


def mode(combat):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": combat, "methodName": "GetCombatInputMode", "args": {}}).encode(), headers={"Content-Type": "application/json"})
    v = json.load(urllib.request.urlopen(r, timeout=5)).get("result")
    return v.get("value", v) if isinstance(v, dict) else v


combat = [x["address"] for x in get("explorer/objects_by_class", className="/Script/SHProto.SHCharacterPlayCombatComponent")["results"]
          if "Default__" not in x["fullName"] and "PersistentLevel" in x["fullName"]][-1]
count, last, end, looks = {}, None, time.time() + float(sys.argv[1]), 0
with open(sys.argv[2], "w", encoding="utf-8") as out:
    def line(text): out.write(datetime.datetime.now().strftime("%H:%M:%S.%f")[:-3] + " " + text + "\n")
    while time.time() < end:
        try:
            if looks % 3 == 0:
                m = mode(combat)
                if m != last: line("=== combat state %s -> %s" % (last, m)); last = m
            for c in get("process_event/recent", count=400)["recent"]:
                n, k = c["callCount"], c["name"]
                if looks and count.get(k) != n and n < RARE: line("%5d  %s" % (n, k.replace("Function ", "")))
                count[k] = n
            looks += 1
        except Exception as e:
            line("(%s)" % e); time.sleep(0.2)
    line("%d looks" % looks)
