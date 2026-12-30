"""shimlag.py <yaw> [name:setting=value,...]...: does light that REALLY changes trail behind? The flashlight is switched on, then off (key F, prison save), 48 finished pictures
in a row over each switch, and a settled picture 3 s later. [ID SH2-082] Printed per set: how much of the way to the settled light is still missing, N pictures after the light began to change
(mean over all patches that change by more than 6 shades; 100 = nothing has happened yet, 0 = settled), and how many pictures until under 5 %."""
import os, sys, threading, time
os.environ["FRAMES"] = "48"; sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools", "sim"))
import numpy as np
import shimplace as sp, shimread as r, shimburst as s, quietkey
quietkey.VK["f"] = 0x46
sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[2:]]; keep = open(s.CV, "rb").read(); base = {c: sp.FRESH[c] for c in sorted({c for _, d in sets for c in d})}
def put(d): open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (c, d.get(c, "%g" % v)) for c, v in base.items()).encode())


def switch():
    t = threading.Timer(0.25, lambda: quietkey.tap("f", 0.08)); t.start(); a = r.patches(s.burst().astype(np.float32)); t.join(); time.sleep(3.0); end = r.patches(s.burst()[-8:].astype(np.float32)).mean(0)
    start = a[:3].mean(0); way = np.abs(end - start); use = way > 6; left = 100 * np.abs(a - end)[:, use].sum(1) / max(1e-6, way[use].sum()); go = int(np.argmax(left < 97)) if (left < 97).any() else -1
    return end.mean() - start.mean(), use.mean(), left, go


try:
    open(s.OFF, "w").write("shimlag\n"); open(s.TURN, "w").write("%s 0\n" % sys.argv[1]); put({}); time.sleep(3.0)
    for rd in (1, 2):
        for tag, d in sets:
            put(d); time.sleep(2.5)
            for _ in range(2):
                up, use, left, go = switch(); L = left[go:]; done = np.argmax(L < 5) if (L < 5).any() else -1
                print("%-7s %d light %s by %5.1f, %2.0f %% of the picture | still missing after 1 2 4 8 16 24 32 pictures: %s | under 5 %% after %s | most beyond the goal %.0f %%" % (tag, rd, "UP  " if up > 0 else "DOWN", up, 100 * use, " ".join("%3.0f" % L[min(n, len(L) - 1)] for n in (1, 2, 4, 8, 16, 24, 32)), done if done >= 0 else ">%d" % len(L), left[:].max()), flush=True)
finally:
    put({}); time.sleep(2.0); open(s.CV, "wb").write(keep); [os.remove(f) for f in (s.ASK, s.TURN, s.OFF) if os.path.exists(f)]; print("back to", {c.split(".")[-1]: s.now_is(c) for c in base})
