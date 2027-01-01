import sys, time, json, urllib.request
sys.path.insert(0, ".")
import eyeshot
from PIL import Image, ImageStat
G="r.Lumen.ScreenProbeGather."
def level():
    v=[]
    for i in range(4):
        eyeshot.take(1.0); im=Image.open(eyeshot.BMP).convert("L"); w,h=im.size
        v.append([ImageStat.Stat(im.crop(b)).mean[0] for b in ((0,h//2,w//2,h),(w//2,h//2,w,h))]); time.sleep(0.3)
    return [round(sum(x[e] for x in v)/len(v),2) for e in (0,1)]
def setv(n,val): return eyeshot.cvar(G+n,val)
sets=[a.split("=") for a in sys.argv[1:]]
def getv(n):
    d=json.load(urllib.request.urlopen("http://127.0.0.1:8899/api/console/cvar?name="+G+n)); return d["float"]
olds={n:getv(n) for n,_ in sets}
import threading
hold=[True]
def holder():
    while hold[0]:
        for n,val in sets: setv(n,val)
        time.sleep(0.25)
if sets: threading.Thread(target=holder,daemon=True).start(); time.sleep(5)
print("settled%s:" % (" with "+str(sets) if sets else ""), level())
setv("Temporal.ClearHistoryEveryFrame","1")
time.sleep(4); print("   raw:", level())
setv("Temporal.ClearHistoryEveryFrame","0"); hold[0]=False; time.sleep(0.5)
for n,v in olds.items(): setv(n,v)
