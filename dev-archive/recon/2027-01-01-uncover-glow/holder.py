"""holder.py <delay s> <seconds> name=value ... : hold console variables against the mod's own table for a while, then put the old values back."""
import json, sys, time, urllib.request
B="http://127.0.0.1:8899/api/console/cvar"
def get(n): return json.load(urllib.request.urlopen(B+"?name="+n, timeout=5))["float"]
def setv(n,v):
    try: urllib.request.urlopen(urllib.request.Request(B, data=json.dumps({"name":n,"value":str(v)}).encode(), headers={"Content-Type":"application/json"}), timeout=5).read()
    except Exception: pass
delay, secs = float(sys.argv[1]), float(sys.argv[2]); sets=[a.split("=") for a in sys.argv[3:]]
time.sleep(delay); old={n:get(n) for n,_ in sets}; t=time.time()
while time.time()-t < secs:
    for n,v in sets: setv(n,v)
    time.sleep(0.25)
for n,v in old.items(): setv(n,v)
print("holder: put back", old)
