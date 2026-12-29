"""spawner.py dump <name> : every readable field of our spawner (the Monster_SP_C on PL-001's place) and of its parts -> dumps/<name>.json
   spawner.py diff <a> <b> : what differs between two dumps (addresses and object names left out)
   spawner.py names <words...> : the spawner's functions with any of the words
[SH2-149 step 7: what does a saved spawner remember of a kill] 2026-12-29. No --help."""
import json, os, re, sys, mq
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, "dumps"); os.makedirs(OUT, exist_ok=True)
CLS = "BlueprintGeneratedClass /Game/Game/AI/Characters/Monster/Monster_SP.Monster_SP_C"
SKIP = ("PrimitiveComponent", "SceneComponent", "ActorComponent", "Object")   # drawing and engine fields: hundreds, none of them ours
AT = (-10055, 30815, 106)
def ours():
    for x in mq.of("/Script/Mai.MaiSpawner", "Monster_SP_C"):
        p = mq.loc(x["address"])
        if isinstance(p, dict) and abs(p["x"] - AT[0]) < 6 and abs(p["y"] - AT[1]) < 6: return x["address"]
def typ(t):
    try: return mq.get("explorer/type", typeName=t)
    except Exception: return None
def fields_of(a, t):
    from concurrent.futures import ThreadPoolExecutor
    want = [x for x in (t or {}).get("fields", []) if x.get("owner") not in SKIP]
    with ThreadPoolExecutor(6) as ex: vals = list(ex.map(lambda x: mq.field(a, x["name"]), want))
    return {"%s.%s" % (x.get("owner"), x["name"]): v for x, v in zip(want, vals)}
if __name__ == "__main__":
    w = sys.argv[1]
    if w == "dump":
        a = ours()
        if not a: sys.exit("no spawner on the place")
        d = {"spawner": fields_of(a, typ(CLS))}
        for k, v in list(d["spawner"].items()):      # its own parts, one level down
            if "MaiReincarnation" in k and isinstance(v, dict) and v.get("address") and "Component" in str(v.get("className", "")) + str(v.get("fullName", "")) and "Monster_SP" in str(v.get("fullName", "")):
                o = mq.get("explorer/object", address=v["address"], depth=0); d[k] = fields_of(v["address"], typ(o.get("classFullName") or "") or typ("Class /Script/Mai." + str(o.get("className"))) or typ("Class /Script/Engine." + str(o.get("className"))))
        json.dump(d, open(os.path.join(OUT, sys.argv[2] + ".json"), "w"), indent=1)
        print(a, {k: len(v) for k, v in d.items()})
        if len(sys.argv) > 3:
            for k, v in d["spawner"].items():
                if not k.startswith(("Actor.", "Object.")): print("  ", k, "=", json.dumps(v)[:170])
    elif w == "diff":
        a, b = (json.load(open(os.path.join(OUT, n + ".json"))) for n in sys.argv[2:4])
        clean = lambda v: re.sub(r"0x[0-9A-Fa-f]+|_\d{6,}", "#", json.dumps(v, sort_keys=True))
        for part in sorted(set(a) | set(b)):
            for k in sorted(set(a.get(part, {})) | set(b.get(part, {}))):
                x, y = a.get(part, {}).get(k), b.get(part, {}).get(k)
                if clean(x) != clean(y): print("%s | %s: %s  ->  %s" % (part, k, json.dumps(x)[:150], json.dumps(y)[:150]))
    elif w == "names":
        for x in typ(CLS).get("methods", []):
            if x.get("owner") not in ("Actor", "Object") and (len(sys.argv) < 3 or any(q.lower() in x["name"].lower() for q in sys.argv[2:])):
                print(x.get("owner"), x["name"], [p["name"] for p in x.get("params", []) if not p["name"].startswith(("CallFunc", "K2Node", "Temp", "L_"))])
