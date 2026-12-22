"""wp.py [key=value ...]: the profile's sh2vr_wirepaint.txt = its lines as they were at the session's start (kept in
wp-base.txt beside this script the first time) plus the given keys. `wp.py` alone puts the start's file back."""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
F = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "sh2vr_wirepaint.txt")
BASE = os.path.join(HERE, "wp-base.txt")
if not os.path.exists(BASE): open(BASE, "w").write(open(F).read())
base = open(BASE).read().rstrip("\n")
extra = "".join("\n%s %s" % tuple(a.split("=", 1)) for a in sys.argv[1:])
open(F, "w").write(base + extra + "\n")
time.sleep(2.5)
print("sh2vr_wirepaint.txt:", (base + extra).replace("\n", " | "))
