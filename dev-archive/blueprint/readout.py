"""readout.py <area name> [--out <folder>] : Gameworld Blueprint's read-out of ONE loaded area of Silent Hill 2.  [ID SH2-237]

The running game (pretend headset or real, UEVR connector on port 8899) is asked for everything it has placed in the part
of the world that is loaded round James: every drawn object's place, turn, size and the size of its shape, every copy of
an instanced shape (grass, litter, fences), and every figure with a skeleton (James, enemies, cloth). Nothing is changed
in the game. The result is ONE file, <out>/<area name>.json, that the Gameworld Blueprint window draws as plain blocks.

The file is the game's own layout: it stays on this PC and is never put on GitHub (the default folder is outside every
repo). Read this header; do not run it with --help.

How it reads (measured 2027-01-01 on build b264, note 2027-01-01h):
  the connector's objects_by_class names every component and its address; a short script inside the game then reads each
  one's numbers straight from memory, 400 components a call:
    SceneComponent  +240  the world box (middle x y z, half sizes x y z), +576 the turn (x y z w), +608 the place,
                    +640 the scale, +392/+393 the visible / hidden bits
    StaticMeshComponent +1416 the shape;   StaticMesh +512 the shape's own box (middle, half sizes)
    InstancedStaticMeshComponent +1536 the list of copies (128 bytes each: a 4 x 4 table of doubles, row by row)
  The offsets are checked before the run: James's own place must be found at +608 of his root, or it stops.
"""
import json, os, sys, time, urllib.parse, urllib.request

B = "http://127.0.0.1:8899/api/"
OUT = r"D:\Gameworld Blueprint\silent-hill-2\areas"
CHUNK = 400
OFF = dict(bounds=240, quat=576, pos=608, scale=640, bits=392, mesh=1416, meshbox=512, inst=1536)
MAX_INSTANCES = 4000          # per component; more than this is grass: only its overall box is kept


def get(p, **q):
    return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=120))


def post(p, d, timeout=120):
    req = urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(req, timeout=timeout))


def lua(code, timeout_ms=60000):
    r = post("lua/exec", {"code": code, "timeout": timeout_ms}, timeout=timeout_ms / 1000 + 20)
    if not r.get("success"):
        sys.exit("readout: the script in the game failed: %s" % str(r.get("error"))[:400])
    return r.get("output") or []


READ = r"""
local O = {bounds=%(bounds)d, quat=%(quat)d, pos=%(pos)d, scale=%(scale)d, bits=%(bits)d, mesh=%(mesh)d, meshbox=%(meshbox)d, inst=%(inst)d}
local rd, rp, ri = mcp.read_double, mcp.read_ptr, mcp.read_int
local function nums(a, n) local t = {} for i = 0, n - 1 do t[#t + 1] = string.format("%%.3f", rd(a + i * 8)) end return table.concat(t, " ") end
local function quat(a) local t = {} for i = 0, 3 do t[#t + 1] = string.format("%%.6f", rd(a + i * 8)) end return table.concat(t, " ") end
for _, e in ipairs(ADDRS) do
  local a, kind = e[1], e[2]
  local ok, line = pcall(function()
    local s = string.format("%%d|%%s|%%s|%%s|%%s|%%d", a, nums(a + O.bounds, 6), quat(a + O.quat), nums(a + O.pos, 3), nums(a + O.scale, 3), ri(a + O.bits) %% 65536)
    if kind >= 1 then
      local m = rp(a + O.mesh)
      if m ~= nil and m ~= 0 then s = s .. string.format("|%%d|%%s", m, nums(m + O.meshbox, 6)) else s = s .. "|0|" end
    end
    if kind == 2 then
      local p, n = rp(a + O.inst), ri(a + O.inst + 8)
      s = s .. "|" .. tostring(n)
      if p ~= nil and p ~= 0 and n > 0 and n <= %(maxinst)d then
        local t = {}
        for i = 0, n - 1 do t[#t + 1] = nums(p + i * 128, 16) end
        s = s .. "|" .. table.concat(t, ";")
      end
    end
    return s
  end)
  print(ok and line or (tostring(a) .. "|ERR " .. tostring(line)))
end
"""


def check_offsets():
    pl = get("player")
    pawn = pl["pawn"]["address"]
    # James's root has no parent, so its own "relative" place (a named field, +296) IS its world place: the unnamed +608 must agree
    out = lua('local rc = mcp.read_property(%d, "RootComponent") local t = {} for _, o in ipairs({296, 304, 312, %d, %d, %d}) do t[#t+1] = string.format("%%.2f", mcp.read_double(rc+o)) end print(table.concat(t, " "))'
              % (int(pawn, 16), OFF["pos"], OFF["pos"] + 8, OFF["pos"] + 16))
    v = [float(x) for x in out[0].split()]
    want, got = tuple(v[:3]), tuple(v[3:])
    if max(abs(a - b) for a, b in zip(want, got)) > 5.0 or abs(want[0]) + abs(want[1]) < 1.0:
        sys.exit("readout: the memory places have moved (James is at %s, the read says %s): a game update? Nothing was read." % (want, got))
    return want, pl["pawn"].get("className") or pl["pawn"].get("class")


def objects(cls):
    return get("explorer/objects_by_class", className="/Script/Engine." + cls, limit=400000).get("results", [])


def split_name(full):
    # "StaticMeshComponent /Game/.../Lv_X.Lv_X.PersistentLevel.Actor_12.StaticMeshComponent0"
    path = full.split(" ", 1)[1] if " " in full else full
    level = path.split(".")[0].rsplit("/", 1)[-1]
    tail = path.split("PersistentLevel.", 1)[1] if "PersistentLevel." in path else path.rsplit("/", 1)[-1]
    parts = tail.split(".")
    return level, parts[0], (parts[-1] if len(parts) > 1 else "")


def main():
    args = [a for a in sys.argv[1:]]
    out = OUT
    if "--out" in args:
        i = args.index("--out"); out = args[i + 1]; del args[i:i + 2]
    if len(args) != 1:
        sys.exit(__doc__)
    area = args[0]
    t0 = time.time()
    james, pawn_class = check_offsets()
    smc = [o for o in objects("StaticMeshComponent") if "Default__" not in o["fullName"]]
    skc = [o for o in objects("SkeletalMeshComponent") if "Default__" not in o["fullName"]]
    rows = {}
    for o in smc:
        rows[int(o["address"], 16)] = (o, 2 if "Instanced" in o["className"] else 1)
    for o in skc:
        rows[int(o["address"], 16)] = (o, 0)
    addrs = list(rows)
    things, meshes, bad = [], {}, 0
    for i in range(0, len(addrs), CHUNK):
        part = addrs[i:i + CHUNK]
        code = "ADDRS = {" + ",".join("{%d,%d}" % (a, rows[a][1]) for a in part) + "}\n" + READ % dict(OFF, maxinst=MAX_INSTANCES)
        for line in lua(code):
            f = line.split("|")
            a = int(f[0])
            if len(f) < 6 or f[1].startswith("ERR"):
                bad += 1; continue
            o, kind = rows[a]
            level, actor, comp = split_name(o["fullName"])
            bits = int(f[5])
            t = dict(id="T%05d" % (len(things) + 1), actor=actor, comp=comp, level=level, cls=o["className"],
                     kind=("figure", "shape", "copies")[kind],
                     box=[float(x) for x in f[1].split()], turn=[float(x) for x in f[2].split()],
                     place=[float(x) for x in f[3].split()], scale=[float(x) for x in f[4].split()],
                     visible=bool(bits & 0x10), hidden=bool(bits & 0x800))
            if kind >= 1 and len(f) > 7 and f[6] != "0":
                t["mesh"] = int(f[6]); t["meshbox"] = [float(x) for x in f[7].split()]
                meshes[t["mesh"]] = None
            if kind == 2 and len(f) > 8:
                t["copies"] = int(f[8])
                if len(f) > 9 and f[9]:
                    t["tables"] = [[float(x) for x in m.split()] for m in f[9].split(";")]
            things.append(t)
        print("  read %d of %d" % (min(i + CHUNK, len(addrs)), len(addrs)), flush=True)
    # every other placed thing as a POINT: spawners, ambush points, items, doors, triggers, save points, links (no shape of its own here)
    skip = ("StaticMeshActor", "DecalActor", "NiagaraActor", "InstancedFoliageActor", "ISM_Actor_C")
    acts = [a for a in get("world/actors", limit=400000).get("actors", [])
            if a["class"] not in skip and not any(w in a["class"] for w in ("Light", "Fog", "Audio", "Sound", "Acoustic", "Reflection", "Landscape", "Camera", "NavMesh", "NavData"))]
    points, byaddr = [], {int(a["address"], 16): a for a in acts}
    al = list(byaddr)
    for i in range(0, len(al), CHUNK):
        code = ("A = {" + ",".join(str(a) for a in al[i:i + CHUNK]) + "}\n" +
                'for _, a in ipairs(A) do local ok, s = pcall(function() local rc = mcp.read_property(a, "RootComponent") if rc == nil or rc == 0 then return a .. "|none" end '
                'local t = {} for o = %d, %d, 8 do t[#t+1] = string.format("%%.6f", mcp.read_double(rc+o)) end return a .. "|" .. table.concat(t, " ") end) print(ok and s or (a .. "|none")) end'
                % (OFF["quat"], OFF["scale"] + 16))
        for line in lua(code):
            a, _, rest = line.partition("|")
            if rest == "none": continue
            v = [float(x) for x in rest.split()]          # quat 4, place 3 (+1 pad), scale 3
            if len(v) < 11 or (abs(v[4]) + abs(v[5]) + abs(v[6])) < 0.01: continue
            o = byaddr[int(a)]
            points.append(dict(id="P%05d" % (len(points) + 1), actor=o["name"], cls=o["class"], turn=v[0:4], place=[round(x, 2) for x in v[4:7]], scale=v[8:11]))
    # the shapes' names, one question each (a few hundred)
    for m in list(meshes):
        try:
            d = get("explorer/summary", address="0x%X" % m)
            meshes[m] = (d.get("name") or d.get("fullName") or "").split(".")[-1].split(" ")[-1]
        except Exception:
            meshes[m] = "?"
    for t in things:
        if "mesh" in t:
            t["shape"] = meshes.get(t.pop("mesh")) or "?"
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, area + ".json")
    doc = dict(area=area, game="silent-hill-2", read=time.strftime("%Y-%m-%d %H:%M"), units="cm, the game's own axes (z up)",
               james=list(james), pawn=pawn_class, things=things, points=points)
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(doc, fh, separators=(",", ":"))
    kinds = {}
    for t in things: kinds[t["kind"]] = kinds.get(t["kind"], 0) + 1
    print("readout: %d points (spawners, items, doors, triggers ...)" % len(points))
    print("readout: %d things (%s), %d could not be read, %d shapes named, %.0f s -> %s  (%.1f MB)"
          % (len(things), ", ".join("%d %s" % (n, k) for k, n in sorted(kinds.items())), bad, len(meshes), time.time() - t0, path, os.path.getsize(path) / 1e6))


if __name__ == "__main__":
    main()
