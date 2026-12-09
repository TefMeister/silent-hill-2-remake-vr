"""q.py: short questions to the running game through the connector (compact answers).
   q.py cls CLASS [limit]     live objects of a class: address, name, place
   q.py enum NAME             an enum's names and values
   q.py type NAME [filter]    a type's fields and methods (names only), filtered
   q.py call ADDR FN [json]   call a function
   q.py field ADDR NAME       read a field
   q.py shot NAME             the pretend headset's picture to NAME.png
   q.py key K [K...]          tap keys, 0.8 s apart
   q.py near CLASS [n]        the n live actors of CLASS nearest to James, with distance
   q.py go X Y Z              move James
   q.py state                 paused? view target, movement mode, in cutscene, where James is"""
import json, math, os, sys, time, urllib.parse
HERE = os.path.dirname(os.path.abspath(__file__))
for d in ("2026-12-09d-b065-load-screen",): sys.path.insert(0, os.path.join(HERE, "..", d))
import pressrun as p
ue = p.ue

def objs(cls, limit=200):
    if not cls.startswith("/"): cls = "/Script/SHProto." + cls   # Git Bash rewrites an argument that starts with a slash
    r = ue.get("/api/explorer/objects_by_class?className=%s&limit=%d" % (urllib.parse.quote(cls), limit))
    return r.get("objects") or r.get("results") or []

def statics():
    return ue.get("/api/explorer/search?query=Default__SHCharacterStatics&limit=1")["results"][0]["address"]

def state():
    pw = ue.pawn()
    gs = ue.get("/api/explorer/search?query=Default__GameplayStatics&limit=1")["results"][0]["address"]
    pc = ue.get("/api/player").get("controller", {}).get("address")
    out = {"paused": ue.call(gs, "IsGamePaused", {"WorldContextObject": pw}).get("result"), "at": ue.loc(pw)}
    if pc:
        vt = ue.call(pc, "GetViewTarget").get("result")
        out["view"] = vt if not isinstance(vt, dict) else (vt.get("fullName") or vt.get("name") or vt.get("address"))
    st = statics()
    for fn in ("IsCharacterInCutscene", "IsCharacterInSyncAction"):
        out[fn] = ue.call(st, fn, {"Character": pw}).get("result")
    return out

if __name__ == "__main__":
    a = sys.argv[1:]
    if a[0] == "cls":
        for o in objs(a[1], int(a[2]) if len(a) > 2 else 60): print(o.get("address"), o.get("fullName") or o.get("name"))
    elif a[0] == "raw": print(json.dumps(ue.get(a[1]))[:int(a[2]) if len(a) > 2 else 3000])
    elif a[0] == "call": print(json.dumps(ue.call(a[1], a[2], json.loads(a[3]) if len(a) > 3 else None))[:2000])
    elif a[0] == "field": print(json.dumps(ue.field(a[1], a[2]))[:2000])
    elif a[0] == "shot": print(p.vb_sim.screenshot(os.path.join(HERE, a[1] + ".png")))
    elif a[0] == "key":
        for k in a[1:]: p.key(k, 0.8)
    elif a[0] == "go": print(ue.setloc(ue.pawn(), float(a[1]), float(a[2]), float(a[3])))
    elif a[0] == "state": print(json.dumps(state()))
    elif a[0] == "near":
        me = ue.loc(ue.pawn()); rows = []
        for o in objs(a[1], 400):
            n = o.get("fullName") or ""
            if "Default__" in n: continue
            l = ue.loc(o["address"])
            if l[0] is None: continue
            rows.append((math.dist(me, l), o["address"], n.split(".")[-1], [round(v) for v in l]))
        for r in sorted(rows)[:int(a[2]) if len(a) > 2 else 12]: print("%7.0f cm  %s  %s  %s" % r)
