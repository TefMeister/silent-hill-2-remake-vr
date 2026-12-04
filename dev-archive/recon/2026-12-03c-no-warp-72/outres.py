import os, re, sys, time
import sky
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
def ms(settle=6.0, take=16.0):
    time.sleep(settle); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", t)]
    return sum(v) / len(v) if v else float("nan")
for sp in sys.argv[1:]:
    sky.cmd("r.ScreenPercentage " + sp); m = ms()
    print("screen percentage %s: %.2f ms = %.0f a second" % (sp, m, 1000 / m), flush=True)
