"""torchtest.py <switches> [how=f|pad|lt]   the flashlight switched <switches> times by the game's own switch, James in play. [ID SH2-183, F-761]
After every switch: is it on now, the brightness the light reads, and the mod's line "torch: a fade is over: N value(s) of the game's
dimmed before the picture". No line after a switch = the late step did not run. how: f = the game's key F posted to its window, pad = the
connector's pad (right stick click), lt = VR Bench's left trigger with the left hand at the left shoulder."""
import os, re, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.join(H, "..")
for d in ("2026-12-03b-graded-bar", "../tools/sim"): sys.path.insert(0, os.path.join(R, d))
import quietkey, ue
quietkey.VK["f"] = 0x46
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
n, how = int(sys.argv[1]), (sys.argv[2] if len(sys.argv) > 2 else "f")


def switch():
    if how == "f": return quietkey.tap("f", 0.10)
    if how == "pad": return ue.post("/api/input/gamepad", {"buttons": {"rightThumb": True, "rs": True, "r3": True}, "duration": 0.15})
    import subprocess; return subprocess.run([sys.executable, os.path.join(R, "..", "tools", "sim", "press.py"), "lt", "0.2"]).returncode


def lamp():   # the flashlight in the level, then its own field LightMain
    for r in ue.get("/api/explorer/search?query=Flashlight_BP_C&limit=60")["results"]:
        if r.get("className") == "Flashlight_BP_C" and "PersistentLevel." in (r.get("fullName") or ""):
            v = ue.field(r["address"], "LightMain"); v = v.get("value", v) if isinstance(v, dict) else v
            return v.get("address") if isinstance(v, dict) else v


L = lamp(); print("the main light:", "found" if L else "NOT FOUND")
if not L: sys.exit(1)
val = lambda x: x.get("value", x) if isinstance(x, dict) else x
good = 0
for i in range(n):
    pos = os.path.getsize(LOG); was = val(ue.field(L, "Intensity")); switch(); time.sleep(2.0)
    with open(LOG, "rb") as f: f.seek(pos); t = f.read().decode("utf-8", "replace")
    said = re.findall(r"(torch: .*|buttons: .*flashlight.*)", t); fade = re.findall(r"a fade is over: (\d+) value", t)
    good += bool(fade)
    print("%s switch %2d: %s -> %s, dimmed before the picture: %s%s" % (time.strftime("%H:%M:%S"), i + 1, was, val(ue.field(L, "Intensity")),
          ",".join(fade) or "NO LINE", "" if fade else "  " + " | ".join(s[:120] for s in said[:3])), flush=True)
print("%d of %d switches with the late step's line" % (good, n))
