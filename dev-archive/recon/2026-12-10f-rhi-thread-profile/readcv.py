import os, sys
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-03c-no-warp-72")); sys.path.insert(0, os.path.join(H, "..", "2026-12-03b-graded-bar"))
import sky
for n in sys.argv[1:]:
    try: print("%-55s %s" % (n, sky.cvar(n)))
    except Exception as e: print("%-55s -- (%s)" % (n, str(e)[:40]))
