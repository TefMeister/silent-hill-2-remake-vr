"""cvardiff.py: which console variables differ between two moments of the running game (the connector, port 8899).

    python cvardiff.py save NAME        every variable's value into a file in the temp folder
    python cvardiff.py diff A B         the variables whose value differs between two saved files"""
import json, os, sys, tempfile, urllib.request

def path(name): return os.path.join(tempfile.gettempdir(), "sh2-cvars-%s.json" % name)

QUERIES = ["", "Lumen", "Reflection", "Screen", "Shadow", "DLSS", "NGX", "Temporal", "Nanite", "Transluc", "Stereo", "vr.", "HZB", "SSR",
           "Occlusion", "Velocity", "TSR", "AntiAliasing", "PostProcess", "Fog", "Hair", "Blur", "DepthOfField", "Distortion", "Refraction",
           "SceneColor", "Downsample", "Custom", "Water", "SSS", "Subsurface", "Bloom", "Exposure", "Tonemap", "sg.", "foliage", "Decal"]
LIMITS = [3000, 2000, 1400, 1000, 700, 500, 400, 300, 200, 120, 60, 30, 10]   # the listing answers 500 when asked for more than it has

def dump():
    out = {}
    for q in QUERIES:
        for n in LIMITS:
            try:
                d = json.load(urllib.request.urlopen("http://127.0.0.1:8899/api/console/cvars?limit=%d%s" % (n, "&query=" + q if q else ""), timeout=60))
            except Exception:
                continue
            for v in d["variables"]:
                if not v.get("isCommand"): out[v["name"]] = v.get("value", v.get("float"))
            break
    return out

def dump_quick():
    """the Lumen variables and the first 3000 of the rest: a few seconds, for use inside a short time window"""
    global QUERIES
    keep = QUERIES; QUERIES = ["", "Lumen"]
    try: return dump()
    finally: QUERIES = keep

if __name__ == "__main__":
    if sys.argv[1] == "save":
        d = dump_quick() if "--quick" in sys.argv else dump(); json.dump(d, open(path(sys.argv[2]), "w")); print("saved %d variables as %s" % (len(d), sys.argv[2]))
    else:
        a, b = json.load(open(path(sys.argv[2]))), json.load(open(path(sys.argv[3])))
        n = 0
        for k in sorted(set(a) | set(b)):
            if a.get(k) != b.get(k):
                n += 1; print("%-70s %s -> %s" % (k, a.get(k), b.get(k)))
        print("%d differ" % n)
