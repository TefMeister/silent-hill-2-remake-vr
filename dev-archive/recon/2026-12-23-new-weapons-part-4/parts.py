"""parts.py: every run-time gun part the plugin has made (ProceduralMeshComponent), asked of the game through the
connector: whose it is, whether the engine would draw it (IsVisible = its own switch AND its owner not hidden), and where
it is in the world. One line per owner. Read-only.

Why: on the real headset on the desk the hand lies out of the picture, so "the kept gun shows again after a second
draw" is proven by the engine's own answer instead of a photo."""
import json, urllib.request, urllib.parse
B = "http://127.0.0.1:8899/api/explorer/"


def get(path, **q):
    return json.load(urllib.request.urlopen(B + path + "?" + urllib.parse.urlencode(q), timeout=10))


def call(addr, name, args=None):
    req = urllib.request.Request(B + "method", data=json.dumps({"address": addr, "methodName": name, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(req, timeout=10))


def value(r):
    for k in ("returnValue", "result", "ReturnValue", "value"):
        if isinstance(r, dict) and k in r: return r[k]
    return r


comps = [x for x in get("objects_by_class", className="/Script/ProceduralMeshComponent.ProceduralMeshComponent")["results"] if "Default__" not in x["fullName"]]
owners = {}
for c in comps:
    owner = c["fullName"].rsplit(".", 1)[0].split(" ", 1)[-1].rsplit(".", 1)[-1]
    vis = value(call(c["address"], "IsVisible"))
    at = value(call(c["address"], "K2_GetComponentLocation"))
    owners.setdefault(owner, []).append((vis, at))
print("%d part(s) from mesh files alive, on %d owner(s)" % (len(comps), len(owners)))
for o, rows in owners.items():
    shown = sum(1 for v, _ in rows if v is True or v == 1 or (isinstance(v, dict) and v.get("ReturnValue")))
    print("  %s: %d part(s), %d drawn by the engine; first at %s" % (o, len(rows), shown, json.dumps(rows[0][1])[:90]))
if comps:
    print("  (raw answer of the first IsVisible: %s)" % json.dumps(call(comps[0]["address"], "IsVisible"))[:160])
