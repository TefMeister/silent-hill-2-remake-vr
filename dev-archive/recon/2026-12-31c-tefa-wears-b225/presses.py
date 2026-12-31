import json,urllib.request,os,sys,time
sys.path.insert(0,os.path.abspath("../2026-12-29d-wakes-gun-saves")); os.chdir("../2026-12-29d-wakes-gun-saves")
import mq, trial as t
j=mq.james(); bag=mq.field(j,"Items")["address"]; own=lambda: mq.call(bag,"GetItemCount",{"ItemDataRowName":"Pistol"})
def post(p,b):
    r=urllib.request.Request("http://127.0.0.1:8899/api/"+p,data=json.dumps(b).encode(),headers={"Content-Type":"application/json"})
    try: return urllib.request.urlopen(r,timeout=5).read().decode()[:160].replace("\n"," ")
    except Exception as e: return "ERR %s %s"%(e, getattr(e,"read",lambda:b"")()[:200])
for name,p,b in (("pad a","input/gamepad",{"buttons":["A"],"durationMs":300}),("pad a 2","input/gamepad",{"button":"a","eventType":"tap","duration":300}),("key e","input/key",{"key":"e","eventType":"tap"}),("key f","input/key",{"key":"f","eventType":"tap"})):
    if own(): break
    print(name, post(p,b), flush=True); time.sleep(2.0); print("   owns", own())
