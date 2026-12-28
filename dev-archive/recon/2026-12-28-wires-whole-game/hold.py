"""hold.py <places-static.txt> <seconds> <x> <y> <z> [more x y z ...]
James held at each place until the mod's count is what the loaded levels hold (or the seconds are over); every change on the way
is printed: a stop of roadwalk.py that was not the same is either a street still arriving (it comes right here) or a fault. [ID SH2-065]"""
import collections, os, re, sys, time, urllib.parse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
import ue
places, seconds, nums = sys.argv[1], float(sys.argv[2]), list(map(float, sys.argv[3:]))
sys.argv = ["expect.py", "-", places]
import expect
OUT = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "log.txt")


def loaded_levels():
    got = ue.get("/api/explorer/objects_by_class?limit=600&className=" + urllib.parse.quote("Class /Script/Engine.Level"))
    return {o["fullName"].split(".")[-2] for o in got["results"]}


def tries(f, *a):          # while the game is stuck loading (up to 12 s after a far jump) the connector answers with an error
    for _ in range(40):
        try: return f(*a)
        except Exception: time.sleep(1)
    raise SystemExit("the connector does not answer any more: is the game still there?")


pawn = tries(ue.pawn)
for x, y, z in zip(nums[0::3], nums[1::3], nums[2::3]):
    near, t0, told = expect.near((x, y, z)), time.time(), None
    while time.time() - t0 < seconds:
        if not tries(ue.setloc, pawn, x, y, z + 5): pawn = tries(ue.pawn)
        time.sleep(0.5)
        got = re.findall(r"wirepaint: \d+ spans handed to the pass \((\d+) within.*?, (\d+) cables", open(OUT, "rb").read().decode("utf-8", "replace"))
        there = tries(loaded_levels)
        here = {l.replace("Lv_", "").replace("_Static", ""): n for l, n in near.items() if l in there}
        now = (int(got[-1][0]), int(got[-1][1]), sum(here.values()))
        if now != told: print("  %4.0f s: counted %d, the loaded levels hold %d (%d cables loaded)  %s" % (time.time() - t0, now[0], now[2], now[1], here), flush=True); told = now
        if time.time() - t0 > 10 and abs(now[0] - now[2]) <= max(4, 0.05 * now[2]): break
    print("%s %6d %6d  %s after %.0f s" % (time.strftime("%H:%M:%S"), x, y, "THE SAME" if abs(told[0] - told[2]) <= max(4, 0.05 * told[2]) else "NOT THE SAME", time.time() - t0), flush=True)
