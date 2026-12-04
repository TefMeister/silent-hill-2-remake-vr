"""debandcost.py [rounds]: the fog's lines pass on / off / on ... by its file, the frame time read from the plugin's
   "alive" lines each time. Prints each step and the mean cost."""
import os, re, sys, time
P = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
LOG = os.path.join(P, "log.txt"); F = os.path.join(P, "sh2vr_deband.txt")
ON, OFF = "1 16 1.5 2 0 1\n", "0 16 1.5 2 0 1\n"
def ms(settle=6.0, take=16.0):
    time.sleep(settle); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", t)]
    return sum(v) / len(v) if v else float("nan")
rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 3
on, off = [], []
for i in range(rounds):
    open(F, "w").write(OFF); m = ms(); off.append(m); print("off %.2f" % m, flush=True)
    open(F, "w").write(ON); m = ms(); on.append(m); print("on  %.2f" % m, flush=True)
print("mean off %.2f, on %.2f: the pass costs %+.2f ms" % (sum(off) / len(off), sum(on) / len(on), sum(on) / len(on) - sum(off) / len(off)))
