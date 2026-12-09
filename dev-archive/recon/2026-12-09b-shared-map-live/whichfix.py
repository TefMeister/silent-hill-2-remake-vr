"""whichfix.py: the eyes now, after a far-light-store-only refresh, then after a blocking-map refresh."""
import time
import eyematch as e
from eyematch import sky


def pulse(c, hold=0.6, settle=3.0):
    sky.cmd(c + " 1"); time.sleep(hold); sky.cmd(c + " 0"); time.sleep(settle)


print("now:                  %.2f (left %.1f, right %.1f)" % e.match("wf-a"), flush=True)
pulse("r.Lumen.RadianceCache.ForceFullUpdate")
print("after the store only: %.2f (left %.1f, right %.1f)" % e.match("wf-b"), flush=True)
pulse("r.AOGlobalDistanceFieldForceFullUpdate")
print("after the map too:    %.2f (left %.1f, right %.1f)" % e.match("wf-c"), flush=True)
