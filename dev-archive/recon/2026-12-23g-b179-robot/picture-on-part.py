"""picture-on-part.py <picture file> [material name part] [slot]: can a part of one of our guns wear a picture file of our own? (SH2-107, note
2026-12-23d). Through the connector, on the running game: the engine reads the file (ImportFileAsTexture2D), a changeable copy of the
pistol's material is made on every piece of the tommy gun, and the picture goes into its slot. Nothing of it survives a restart."""
import json, sys, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/explorer/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + "?" + urllib.parse.urlencode(q), timeout=20))


def call(a, n, args=None):
    r = urllib.request.Request(B + "method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    v = json.load(urllib.request.urlopen(r, timeout=20))
    if "result" not in v: return v
    v = v["result"]
    return v.get("value", v) if isinstance(v, dict) and "value" in v else v


def objs(cls): return get("objects_by_class", className=cls)["results"]


def addr(v): return v.get("address") if isinstance(v, dict) else v


pic, want, slot = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else "Handgun_02_A_MI"), (sys.argv[3] if len(sys.argv) > 3 else "Albedo0")
found = get("search", query="Default__KismetRenderingLibrary", limit=5)
lib = [x for x in found.get("results", found.get("objects", [])) if "KismetRenderingLibrary" in json.dumps(x)][0]["address"]
pieces = [x for x in objs("/Script/ProceduralMeshComponent.ProceduralMeshComponent") if "Default__" not in x["fullName"] and "WeaponPistol" in x["fullName"]]
guns = {}
for x in pieces: guns.setdefault(x["fullName"].rsplit(".", 1)[0], []).append(x["address"])
gun = sorted(guns)[0]            # the last made pistol-class gun has the lowest number = the tommy gun
print("gun", gun.rsplit(".", 1)[-1], "pieces", len(guns[gun]))
tex = call(lib, "ImportFileAsTexture2D", {"WorldContextObject": guns[gun][0], "Filename": pic})
print("the engine read the file:", tex)
if not addr(tex): sys.exit("no texture came back")
print("  size", call(addr(tex), "Blueprint_GetSizeX"), "x", call(addr(tex), "Blueprint_GetSizeY"))
mats = [x for x in get("search", query=want, limit=20).get("results", []) if "MaterialInstanceConstant" in json.dumps(x)]
print("material:", mats[0]["fullName"] if mats else "NOT IN MEMORY")
if not mats: sys.exit(1)
for a in guns[gun]:
    mid = call(a, "CreateDynamicMaterialInstance", {"ElementIndex": 0, "SourceMaterial": mats[0]["address"], "OptionalName": "None"})
    if not addr(mid): print("  piece", a, "no copy:", mid); continue
    call(addr(mid), "SetTextureParameterValue", {"ParameterName": slot, "Value": addr(tex)})
    back = call(addr(mid), "K2_GetTextureParameterValue", {"ParameterName": slot})
    print("  piece", a, "wears", (back or {}).get("name", back) if isinstance(back, dict) else back)
