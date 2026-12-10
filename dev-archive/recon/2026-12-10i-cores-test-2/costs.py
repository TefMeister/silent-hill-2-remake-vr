"""costs.py <test> ...: what does each setting cost, A/B/A, with ab.py's clean readings (never paused, no pad box)?
A test is name=B:A (a console setting: B for the middle reading, A before and after, A left in) or
file:<profile file>=B:A (a switch file of the mod; A "-" = no file)."""
import os, sys, time
import ab
m = ab.m; P = m.PROFILE
def put(t, v):
    name = t.split("=")[0]
    if name.startswith("file:"):
        f = os.path.join(P, name[5:])
        if v == "-":
            if os.path.exists(f): os.remove(f)
        else: open(f, "w").write(v + "\n")
        time.sleep(m.SWITCH_WAIT_S)
    else: m.sky.cmd("%s %s" % (name, v))
try:
    for t in sys.argv[1:]:
        b, a = t.split("=")[1].split(":")
        put(t, a); x = ab.ms(); put(t, b); y = ab.ms(); put(t, a); z = ab.ms()
        print("%-58s %s %.2f  %s %.2f  %s %.2f  -> %s costs %+.2f ms" % (t.split("=")[0], a, x, b, y, a, z, b, y - (x + z) / 2), flush=True)
except m.Hurt as e: print("STOP:", e); sys.exit(2)
