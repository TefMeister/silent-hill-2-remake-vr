"""mq.py <word> ... : the throwaway look at the mannequin room (SH2-149 step 1, 2026-12-29). Throwaway save only.
  where                    James's place, facing and health
  god                      James's own god mode, a toggle (realenemy.py's)
  slow [factor]            every Character that is not James slowed (0.03); 1 = back to normal
  health [secs]            one line whenever James's health changes (the watch for unattended runs)
  spawners [word]          every MaiSpawner loaded: class, name, place, distance from James, its figure
  actors <word> [metres]   actors whose class or name holds <word>, nearest first
  names <class> <words..>  the functions and fields of a class (and its parents) with any of the words in the name
  go x y z                 James moved there (a jump of over 100 m is done in steps)
No --help."""
import json, math, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=20))


def call(a, n, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    try: v = json.load(urllib.request.urlopen(r, timeout=10)).get("result")
    except Exception as e: return "ERR " + str(e)
    return v.get("value", v) if isinstance(v, dict) and "value" in v else v


def field(a, n):
    try: return get("explorer/field", address=a, fieldName=n).get("value")
    except Exception as e: return "ERR " + str(e)


def of(cls, word="", limit=500): return [x for x in get("explorer/objects_by_class", className=cls, limit=limit)["results"] if "Default__" not in x["fullName"] and word in x["fullName"]]


def james(): return get("player")["pawn"]["address"]


def loc(a): return call(a, "K2_GetActorLocation")


def dist(p, q): return math.sqrt(sum((p[k] - q[k]) ** 2 for k in "xyz"))


def short(full): return full.split(".")[-1].split(":")[-1]


if __name__ == "__main__":
    w = sys.argv[1]; j = james(); at = loc(j)
    if w == "where":
        h = field(j, "Health"); print("James at %.0f %.0f %.0f" % (at["x"], at["y"], at["z"]), "facing", call(j, "K2_GetActorRotation"), "| health part", h.get("address") if isinstance(h, dict) else h)
    elif w == "god":
        print("god mode toggled:", call(field(j, "Health")["address"], "SHDebug_Character_Health_GodMode"))
    elif w == "slow":
        f = float(sys.argv[2]) if len(sys.argv) > 2 else 0.03
        n = 0
        for c in of("/Script/Engine.Character"):
            if c["address"] != j:
                r = urllib.request.Request(B + "explorer/field", data=json.dumps({"address": c["address"], "fieldName": "CustomTimeDilation", "value": f}).encode(), headers={"Content-Type": "application/json"})
                try: urllib.request.urlopen(r, timeout=8); n += 1
                except Exception as e: print("  not", short(c["fullName"]), e)
        print(n, "figures at speed", f)
    elif w == "spawners":
        word = sys.argv[2] if len(sys.argv) > 2 else ""
        rows = []
        for s in of("/Script/Mai.MaiSpawner", word):
            p = loc(s["address"])
            if not isinstance(p, dict): continue
            e = call(s["address"], "GetSpawnedActor")
            rows.append((dist(p, at), s, p, e))
        for d, s, p, e in sorted(rows, key=lambda r: r[0]):
            print("%7.1f m  %s  %s  at %.0f %.0f %.0f  figure: %s" % (d / 100, s.get("className", "?"), short(s["fullName"]), p["x"], p["y"], p["z"], (e.get("className"), e.get("address")) if isinstance(e, dict) else e))
        print(len(rows), "spawners")
    elif w == "actors":
        word = sys.argv[2].lower(); far = float(sys.argv[3]) * 100 if len(sys.argv) > 3 else 1e12
        rows = []
        for a in get("world/actors", filter=sys.argv[2], limit=2000).get("actors", []):
            p = loc(a["address"])
            if isinstance(p, dict) and dist(p, at) <= far: rows.append((dist(p, at), a, p))
        for d, a, p in sorted(rows, key=lambda r: r[0]):
            print("%7.1f m  %s  %s  at %.0f %.0f %.0f  %s" % (d / 100, a.get("className", a.get("class", "?")), a.get("name", short(a.get("fullName", "?"))), p["x"], p["y"], p["z"], a["address"]))
        print(len(rows), "actors with", word)
    elif w == "health":
        h = field(j, "Health")["address"]; last = None; end = time.time() + float(sys.argv[2])
        while time.time() < end:
            v = call(h, "GetHealthValue")
            if v != last: last = v; print(time.strftime("%H:%M:%S"), "health", v, flush=True)
            time.sleep(0.5)
    elif w == "go":
        to = dict(zip("xyz", map(float, sys.argv[2:5]))); n = max(1, int(dist(at, to) // 8000) + 1)
        for i in range(1, n + 1):
            step = {k: at[k] + (to[k] - at[k]) * i / n for k in "xyz"}
            print("moved:", call(j, "K2_SetActorLocation", {"NewLocation": step, "bSweep": False, "bTeleport": True}), "%.0f %.0f %.0f" % (step["x"], step["y"], step["z"])); time.sleep(2 if n > 1 else 0)
    elif w == "names":
        words = [x.lower() for x in sys.argv[3:]]
        t = get("explorer/type", typeName=sys.argv[2])
        for kind in ("fields", "methods"):
            for x in t.get(kind, []):
                if any(k in x.get("name", "").lower() for k in words): print(kind[:-1], x.get("owner", ""), x.get("name"), x.get("type", ""), x.get("params", ""))


def shot(path, width=1100):
    """the game's own picture saved as a jpg (the connector's screenshot), for reading by eye"""
    import base64
    d = get("screenshot", maxWidth=width, quality=80)
    open(path, "wb").write(base64.b64decode(d["data"])); return path


def find(word, limit=400, kinds=None):
    """objects with the word in their full name: (class, full name, address), compact"""
    out = []
    for x in get("explorer/search", query=word, limit=limit).get("results", []):
        if kinds is None or x.get("className") in kinds: out.append((x.get("className"), x.get("fullName"), x.get("address")))
    return out
