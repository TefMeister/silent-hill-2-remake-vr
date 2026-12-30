"""shimcost.py <rounds> [name:setting=value,...]...: what a set of light settings costs the card, where James stands now. [ID SH2-082]
The engine's own whole-frame card time (gputime.py, 2026-12-26), 12 readings in 6 s, 4 s after the change; sets in turn; everything put back. Own runs only (it changes settings)."""
import os, sys, time
sys.dont_write_bytecode = True; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-26c-breakdown"))
import numpy as np
import shimburst as s, shimplace as sp, gputime as g

if __name__ == "__main__":
    rounds = int(sys.argv[1]); sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[2:]]; b = g.base(g.pid()); all_ = {}
    wrong = {c: s.now_is(c) for c, v in sp.FRESH.items() if not sp.same(s.now_is(c), v)}
    if wrong or not b: raise SystemExit("not as after a start, or no load address: %s" % wrong)
    base = {c: s.now_is(c) for c in sorted({c for _, d in sets for c in d})}; keep = open(s.CV, "rb").read(); put = lambda d: open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (c, d.get(c, "%g" % v)) for c, v in base.items()).encode())
    if None in base.values(): raise SystemExit("a setting is not known: %s" % base)
    try:
        open(s.OFF, "w").write("shimcost\n")
        for _ in range(rounds):
            for tag, d in sets:
                put(d); time.sleep(4.0); v = []
                for _ in range(12): v.append(g.sample(b)[0]); time.sleep(0.5)
                all_.setdefault(tag, []).append(float(np.median(v)))
    finally:
        put({}); time.sleep(2.0); open(s.CV, "wb").write(keep); [os.remove(f) for f in (s.OFF,) if os.path.exists(f)]
    for t, v in all_.items(): print("%-9s card %.2f ms   (rounds: %s)" % (t, np.mean(v), " ".join("%.2f" % x for x in v)))
    print("back:", all(sp.same(s.now_is(c), v) for c, v in base.items()))
