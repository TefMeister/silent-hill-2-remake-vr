"""haze.py : the fog numbers of the game's weather volumes, read and changed in the RUNNING game.   [ID SH2-240]  2027-01-01

Found 2027-01-01 (note 2027-01-01i): the fog component is only the weather controller's puppet; the numbers it is given come
from the level's weather volumes (class AtmosphereCtrlVolume, named SHPostprocessVolume_N), each with a whole block of fog
settings. A number written into the volume reaches the fog within a second; a number written to the fog itself is put back.

    haze.py show                     every loaded volume with its fog numbers
    haze.py set k=v ...              write into every OUTDOOR volume (its own fog-box thickness over 0.9 when first seen)
                                     keys: box (0/1 the rolling fog box), density, falloff, start, second, maxop,
                                           cutoff, scale (FogDistanceScale), intens (FogIntensityMultiplier),
                                           sfalloff / soffset (the second fog's falloff and height), camrel, origin,
                                           darken (0/1 the game's own far darkening), dexp, ddepth, dfade, noise, speed
    haze.py set --all k=v ...        the same into every volume, indoor ones too
    haze.py back                     every changed number back to what it was when first seen (kept in haze-first.json
                                     in the temp folder; the file is only good for the game run it was made in)
Read and write go through the connector (port 8899). Nothing is changed on disk in the game."""
import json, os, struct, sys, tempfile, urllib.request

B = "http://127.0.0.1:8899/api/"
FOG_AT = 6268          # AtmosphereCtrlVolume.ExponentialFogSettings (asked from the game at start, this is the fallback)
KEYS = {               # name: (offset in SHPostprocessExpFog, kind)
    "box": (76, "b"), "density": (4, "f"), "falloff": (24, "f"), "maxop": (28, "f"), "start": (32, "f"), "cutoff": (36, "f"),
    "second": (40, "f"), "sfalloff": (44, "f"), "soffset": (48, "f"), "camrel": (117, "b"), "origin": (120, "f"),
    "darken": (124, "b"), "dexp": (144, "f"), "ddepth": (148, "f"), "dfade": (152, "f"), "noise": (176, "f"), "speed": (180, "f"), "ext": (104, "f"), "voldist": (108, "f"), "scale": (168, "f"), "intens": (184, "f"),
}
OUTDOOR_OVER = 0.9     # the same line bounce.cpp draws: thicker than this = under open sky
FIRST = os.path.join(tempfile.gettempdir(), "haze-first.json")


def get(p):
    return json.load(urllib.request.urlopen(B + p, timeout=60))


def mem(addr, size):
    d = get("explorer/memory?address=0x%X&size=%d" % (addr, size))["dump"]
    out = b""
    for line in d.splitlines():
        hx = line[18:18 + 50].split("|")[0].split()
        out += bytes(int(x, 16) for x in hx[:16])
    return out[:size]


def poke(addr, data):
    r = urllib.request.Request(B + "explorer/memory", data=json.dumps({"address": "0x%X" % addr, "bytes": data.hex(" ")}).encode(),
                               headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=20)).get("ok")


def fog_at():
    try:
        t = get("explorer/type?typeName=/Script/PostProcessVolumeEx.AtmosphereCtrlVolume")
        return [f["offset"] for f in t["fields"] if f["name"] == "ExponentialFogSettings" and f.get("owner") == "AtmosphereCtrlVolume"][0]
    except Exception:
        return FOG_AT


def volumes():
    at = fog_at()
    r = get("explorer/objects_by_class?className=/Script/PostProcessVolumeEx.AtmosphereCtrlVolume&limit=400")
    out = []
    for x in r["results"]:
        if "Default__" in x["fullName"]:
            continue
        a = int(x["address"], 16) + at
        raw = mem(a, 224)
        vals = {k: (raw[o] if kind == "b" else round(struct.unpack_from("<f", raw, o)[0], 5)) for k, (o, kind) in KEYS.items()}
        out.append((x["fullName"].split(" ", 1)[1].split("/")[-1], a, vals))
    return out


def first_seen(vols):
    seen = json.load(open(FIRST)) if os.path.exists(FIRST) else {}
    new = False
    for name, a, vals in vols:
        key = "%s@%X" % (name, a)
        if key not in seen:
            seen[key] = vals; new = True
    if new:
        json.dump(seen, open(FIRST, "w"), indent=1)
    return seen


def write(a, k, v):
    o, kind = KEYS[k]
    return poke(a + o, bytes([1 if float(v) else 0]) if kind == "b" else struct.pack("<f", float(v)))


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else "show"
    vols = volumes()
    seen = first_seen(vols)
    if cmd == "show":
        for name, a, vals in vols:
            print("%-62s %s" % (name[-62:], " ".join("%s %s" % kv for kv in vals.items())))
    elif cmd == "set":
        every = "--all" in sys.argv
        want = dict(x.split("=", 1) for x in sys.argv[2:] if "=" in x)
        n = 0
        for name, a, vals in vols:
            if not every and seen["%s@%X" % (name, a)]["ext"] <= OUTDOOR_OVER:
                continue
            for k, v in want.items():
                write(a, k, v)
            n += 1
        print("set %s in %d of %d volumes" % (want, n, len(vols)))
    elif cmd == "back":
        n = 0
        for name, a, vals in vols:
            was = seen.get("%s@%X" % (name, a))
            for k, v in (was or {}).items():
                if vals[k] != v:
                    write(a, k, v); n += 1
        print("%d number(s) put back" % n)
    else:
        sys.exit(__doc__)
