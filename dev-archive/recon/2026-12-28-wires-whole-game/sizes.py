"""sizes.py <x> <y> <z> [size size ...] : does the painting go on when the inner picture size changes and a menu comes up?
James held at a place with wires; r.ScreenPercentage goes through the sizes (the line in sh2vr_devcvars.txt, put back at the
end), the inventory is opened and shut with Escape-free posted keys between two of them; then every 20-second line of the mod is
printed: `views painted` must stay level with `passes added`. [ID SH2-065] cause 2 (note 2026-12-28b)."""
import os, re, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar")); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen"))
import ue, pressrun as p
P = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
CV, OUT = os.path.join(P, "sh2vr_devcvars.txt"), os.path.join(P, "log.txt")
x, y, z = map(float, sys.argv[1:4]); sizes = sys.argv[4:] or ["58", "67", "58", "67"]
keep = open(CV, "rb").read(); start = os.path.getsize(OUT); pawn = ue.pawn()
def hold(s):
    t = time.time()
    while time.time() - t < s: ue.setloc(pawn, x, y, z + 5); time.sleep(0.5)
try:
    hold(12)
    for i, n in enumerate(sizes):
        open(CV, "wb").write(re.sub(rb"(?m)^r\.ScreenPercentage \S+", b"r.ScreenPercentage " + n.encode(), keep))
        print(time.strftime("%H:%M:%S"), "size", n, flush=True); hold(9)
        if i == 1:
            print(time.strftime("%H:%M:%S"), "menu up", flush=True); p.key("escape", 0.2); time.sleep(4); p.key("escape", 0.2); time.sleep(1.5)
finally:
    open(CV, "wb").write(keep)
hold(22)
new = open(OUT, "rb").read()[start:].decode("utf-8", "replace")
for l in new.splitlines():
    if re.search(r"wirepaint: (in the last|our copy of trace picture 0|ALMOST|.*(set|given back|format).*)|ScreenPercentage|menu", l) and "place:" not in l: print(l[12:20], l[l.find("[sh2vr]") + 8:][:260])
