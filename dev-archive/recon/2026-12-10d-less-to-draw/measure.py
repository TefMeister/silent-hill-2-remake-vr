"""measure.py <inner size> <test> ... : A/B/A frame time for each test, and it STOPS when James is hurt.

A test is `name=value[,name=value]` (console settings, put back after) or `file:<profile file>=<number>` (a switch
file of the mod, written, waited for, put back). The frame time is the plugin's `alive:` line in the UEVR log.

Made 2026-12-10 after James was killed during a long still measurement and nobody noticed (Tefa: "keep an eye on
James health or there has to be some indicator that tells you when player dies, otherwise a lot of time and usage
gets wasted"). Before and after every reading the log is checked: a `watch: health N (was M)` line with N < M, or no
`alive:` line at all (the game gone, paused or on a death screen), ends the run with exit code 2 and one loud line.
"""
import os, re, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-03c-no-warp-72"))
sys.path.insert(0, os.path.join(H, "..", "2026-12-03b-graded-bar"))
import sky

PROFILE = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
LOG = os.path.join(PROFILE, "log.txt")
SETTLE_S, TAKE_S = 6.0, 14.0   # wait after a change, then the stretch that is read
SWITCH_WAIT_S = 13.0           # the mod reads its switch files every 5 s; 7 s was too short once (2026-12-10)


class Hurt(Exception):
    pass


def read_from(pos):
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos)
        return f.read()


def check(text):
    """Raises Hurt when the log stretch shows James losing health."""
    for now, was in re.findall(r"watch: health (\d+) \(was (\d+)\)", text):
        if int(now) < int(was):
            raise Hurt("JAMES IS BEING HURT: health %s (was %s)" % (now, was))


def box_up():
    """The game's "Your controller has been disconnected" box (LostPadWidget). While it is up the game sits at a flat
    90 pictures a second whatever is switched (11.1 ms; Tefa saw it 2026-12-10, and three A/B/A rounds read 11.10
    on every line the same evening), so no time taken with it up means anything."""
    try:
        import ue
        for o in ue.get("/api/explorer/objects_by_class?className=/Script/GameBase.LostPadWidget&limit=10")["results"]:
            if "Default__" not in o["fullName"] and ue.call(o["address"], "IsVisible").get("result"): return True
    except Exception:
        pass
    return False


def clear_box():
    """Dismisses the box with Enter (the game's own way); True when one was up."""
    if not box_up(): return False
    import ue
    ue.post("/api/input/key", {"key": "enter", "eventType": "tap"}); time.sleep(2.0)
    # 2026-12-10: that Enter left the PAUSE MENU up and 5.5 minutes of readings were of a paused game. Leave it the
    # game's way (ReturnToGame on the pause menu), else the engine's own switch; never a second Enter (in play it pauses).
    try:
        gs = ue.get("/api/explorer/search?query=Default__GameplayStatics&limit=1")["results"][0]["address"]
        paused = lambda: bool(ue.call(gs, "IsGamePaused", {"WorldContextObject": ue.pawn()}).get("result"))
        if paused():
            d = ue.get("/api/explorer/search?query=InGameMenuWidget_BP_C%20/Engine/Transient&limit=5")
            for r in d["results"]:
                if r["className"] == "InGameMenuWidget_BP_C": ue.call(r["address"], "ReturnToGame")
            time.sleep(1.0)
            if paused(): ue.call(gs, "SetGamePaused", {"WorldContextObject": ue.pawn(), "bPaused": False}); time.sleep(0.5)
            print("  (the game was left paused behind the box: unpaused, paused now: %s)" % paused(), flush=True)
    except Exception:
        pass
    print("  (the controller-disconnected box was up: dismissed with Enter%s)" % ("" if not box_up() else ", STILL UP"), flush=True)
    return True


def ms():
    for attempt in range(4):
        clear_box()
        time.sleep(SETTLE_S)
        pos = os.path.getsize(LOG)
        time.sleep(TAKE_S)
        if not clear_box(): break      # the box came up during the reading: thrown away, taken again
    else:
        raise Hurt("THE CONTROLLER-DISCONNECTED BOX KEEPS COMING BACK: no clean reading in 4 tries")
    text = read_from(pos)
    check(text)
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", text)]
    if not v:
        raise Hurt("NO HEARTBEAT WITH A PAWN: the game is gone, paused, loading or on the death screen")
    return sum(v) / len(v)


NO_FILE = "<no file>"


def apply(test):
    """Applies a test and returns what puts it back."""
    if test.startswith("file:"):
        name, value = test[5:].split("=")
        p = os.path.join(PROFILE, name)
        old = open(p).read() if os.path.exists(p) else NO_FILE
        open(p, "w").write(value + "\n")
        time.sleep(SWITCH_WAIT_S)
        return old
    sets = [x.split("=") for x in test.split(",")]
    old = {n: sky.cvar(n) for n, _ in sets}
    for n, v in sets: sky.cmd("%s %s" % (n, v))
    return old


def put_back(test, old):
    if test.startswith("file:"):
        p = os.path.join(PROFILE, test[5:].split("=")[0])
        if old == NO_FILE:
            if os.path.exists(p): os.remove(p)
        else:
            open(p, "w").write(old)
        time.sleep(SWITCH_WAIT_S)
        return
    for n in old: sky.cmd("%s %g" % (n, old[n]))


def main():
    size = sys.argv[1]
    start = os.path.getsize(LOG)
    sky.cmd("r.ScreenPercentage %s" % size)
    try:
        a = ms()
        for test in sys.argv[2:]:
            old = apply(test)
            try:
                b = ms()
            finally:
                put_back(test, old)
            a2 = ms()
            print("%-78s A %.2f  B %.2f  A2 %.2f  saves %+.2f ms" % (test, a, b, a2, (a + a2) / 2 - b), flush=True)
            a = a2
    except Hurt as e:
        print("STOP: %s. Nothing after this line was measured." % e, flush=True)
        sys.exit(2)
    finally:
        sky.cmd("r.ScreenPercentage 58")
    check(read_from(start))


if __name__ == "__main__":
    main()
