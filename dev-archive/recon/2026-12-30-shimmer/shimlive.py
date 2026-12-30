"""shimlive.py [minutes]: a PERSON in the headset compares light settings in his own game, hands-free. [ID SH2-082]
Once he has walked a metre and then stood still for 4 seconds: a long low beep, then the sets one after the other, 14 seconds each, N beeps = set N, twice through; a long low
beep = over, everything as before. Only light settings change (the settings file, the switch that keeps our own rows from putting them back): no jump, no turn, no save. Ends by itself when the game closes."""
import os, sys, time, winsound
sys.dont_write_bytecode = True
import shimburst as s, shimwatch as w
G = "r.Lumen.ScreenProbeGather.Temporal."; HOLD = 14
SETS = [("memory32", {G + "MaxFramesAccumulated": 32}), ("64+quick", {G + "MaxFramesAccumulated": 64, G + "FractionOfLightingMovingForFastUpdateMode": 0.02, G + "MaxFastUpdateModeAmount": 1}),
        ("old10", {G + "MaxFramesAccumulated": 10}), ("64 as b219", {G + "MaxFramesAccumulated": 64})]


def tail(): return w.places(open(s.LOG, "rb").read()[-60000:].decode("utf-8", "replace").splitlines())


def running(): return time.time() - os.path.getmtime(s.LOG) < 8


if __name__ == "__main__":
    names = sorted({c for _, d in SETS for c in d}); base = {c: s.now_is(c) for c in names}; print("now:", {c.split(".")[-1]: v for c, v in base.items()}, flush=True)
    if None in base.values() or "--look" in sys.argv: raise SystemExit("looked only" if None not in base.values() else "a setting is not known: nothing done")
    keep = open(s.CV, "rb").read(); end = time.time() + 60 * float(sys.argv[1] if len(sys.argv) > 1 else 30); here = tail()[-1][1:]
    put = lambda d: open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %g\n" % (c, d.get(c, v)) for c, v in base.items()).encode())
    while time.time() < end and running() and not w.wants(tail(), here): time.sleep(1.0)
    if time.time() >= end or not running(): raise SystemExit("not started: the time is over or the game closed")
    try:
        open(s.OFF, "w").write("shimlive\n"); winsound.Beep(400, 700)
        for rd in (1, 2):
            for n, (tag, d) in enumerate(SETS, 1):
                if not running(): raise SystemExit("the game closed")
                put(d); time.sleep(0.8); [(winsound.Beep(900, 130), time.sleep(0.12)) for _ in range(n)]
                print(time.strftime("%H:%M:%S"), "round", rd, "number", n, tag, {c.split(".")[-1]: s.now_is(c) for c in names}, "James at", tail()[-1][1:], flush=True); time.sleep(HOLD)
    finally:
        put({}); time.sleep(2.0); open(s.CV, "wb").write(keep); os.path.exists(s.OFF) and os.remove(s.OFF); winsound.Beep(400, 700); print("over, back to", {c.split(".")[-1]: s.now_is(c) for c in names} if running() else "(game closed)", flush=True)
