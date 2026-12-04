"""fogthick.py: does the fog's THICKNESS cost frame time? A / B / A on the level's height fog component: the
   volumetric fog's extinction scale (thickness), the fog density, and the volumetric fog's distance with fewer
   slices. Frame time from the plugin's "alive" lines; a picture of the game window kept for each B."""
import os, re, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03c-no-warp-72"))
import sky, ue
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
def ms(settle=6.0, take=16.0):
    time.sleep(settle); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", t)]
    return sum(v) / len(v) if v else float("nan")
fog = sky.find("ExponentialHeightFogComponent")[0][0]
def val(f): return ue.field(fog, f)["value"]
def setv(method, v): return ue.call(fog, method, {"NewValue": v})
ext0, den0, dist0 = val("VolumetricFogExtinctionScale"), val("FogDensity"), val("VolumetricFogDistance")
z0 = sky.cvar("r.VolumetricFog.GridSizeZ")
print("fog as found: extinction %.3f, density %.4f, volumetric distance %.0f, slices %g" % (ext0, den0, dist0, z0), flush=True)
out = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "fogthick.tsv"), "a", encoding="utf-8")
def test(name, do, undo):
    a = ms(); do(); b = ms(); look = sky.look("fog_" + name, 0.3); undo(); a2 = ms()
    s = "%s\tA %.2f\tB %.2f\tA2 %.2f\tcost %+.2f ms\tpicture mean %s" % (name, a, b, a2, b - (a + a2) / 2, look)
    print(s, flush=True); out.write(s + "\n"); out.flush()
print("picture as found:", sky.look("fog_asfound", 0.3), flush=True)
test("extinction_half", lambda: setv("SetVolumetricFogExtinctionScale", ext0 * 0.5), lambda: setv("SetVolumetricFogExtinctionScale", ext0))
test("extinction_quarter", lambda: setv("SetVolumetricFogExtinctionScale", ext0 * 0.25), lambda: setv("SetVolumetricFogExtinctionScale", ext0))
test("density_half", lambda: ue.call(fog, "SetFogDensity", {"Value": den0 * 0.5}), lambda: ue.call(fog, "SetFogDensity", {"Value": den0}))
def near(): setv("SetVolumetricFogDistance", dist0 * 96.0 / 148.0); sky.cmd("r.VolumetricFog.GridSizeZ 96")
def far(): setv("SetVolumetricFogDistance", dist0); sky.cmd("r.VolumetricFog.GridSizeZ %g" % z0)
test("distance_45m_slices_96", near, far)
print("put back: extinction %.3f, density %.4f, distance %.0f, slices %g" % (val("VolumetricFogExtinctionScale"), val("FogDensity"), val("VolumetricFogDistance"), sky.cvar("r.VolumetricFog.GridSizeZ")))
