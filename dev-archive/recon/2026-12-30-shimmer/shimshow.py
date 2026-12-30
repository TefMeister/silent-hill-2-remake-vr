"""shimshow.py <2|3|4> <seconds> [name:setting=value,...]...: the same place under several settings for a PERSON at the monitor: N beeps = set number N, twice through. [ID SH2-082]
James hidden, the view swaying as in shimplace.py. Say the numbers only, tell what they are after the person has chosen. Ends with everything as after a start."""
import os, sys, time, winsound
sys.dont_write_bytecode = True
import shimplace as sp, shimburst as s, ue
k, hold = sys.argv[1], float(sys.argv[2]); sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[3:]]
keep = open(s.CV, "rb").read(); base = {c: sp.FRESH[c] for c in sorted({c for _, d in sets for c in d})}; x, y, z, want = sp.PLACES[k]; want += int(os.environ.get("TURN_BY", "0")); p = ue.pawn()


def put(d): open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (c, d.get(c, "%g" % v)) for c, v in base.items()).encode())


try:
    open(s.OFF, "w").write("shimshow\n"); open(s.TURN, "w").write("0 0\n"); ue.setloc(p, x, y, z); ue.call(p, "SetActorHiddenInGame", {"bNewHidden": True}); time.sleep(3.0); turn = (want - (sp.cam_yaw(s.LOG) or 0) + 180) % 360 - 180
    open(s.TURN, "w").write("%d 0 0.5 1\n" % turn); time.sleep(5.0)
    for rd in (1, 2):
        for n, (tag, d) in enumerate(sets, 1):
            put(d); time.sleep(1.5)
            for _ in range(n): winsound.Beep(900, 130); time.sleep(0.12)
            print(time.strftime("%H:%M:%S"), "round", rd, "number", n, tag, {c.split(".")[-1]: s.now_is(c) for c in base}, flush=True); time.sleep(hold)
finally:
    put({}); time.sleep(2.0); open(s.CV, "wb").write(keep); [os.remove(f) for f in (s.TURN, s.OFF) if os.path.exists(f)]; ue.call(p, "SetActorHiddenInGame", {"bNewHidden": False}); winsound.Beep(500, 600); print("done, back to", {c.split(".")[-1]: s.now_is(c) for c in base})
