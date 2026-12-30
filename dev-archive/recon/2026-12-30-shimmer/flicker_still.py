import subprocess, sys, os
import numpy as np
clip, t0, dur, W, H, out = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4]), int(sys.argv[5]), sys.argv[6]
p = subprocess.Popen(["ffmpeg","-v","error","-ss",t0,"-t",dur,"-i",clip,"-vf","format=gray","-f","rawvideo","-"],stdout=subprocess.PIPE)
B=16
prev=None; prevd=None; n=0; rep=0
s=None
bl=[]; glob=[]
back=None
while True:
    b=p.stdout.read(W*H)
    if len(b)<W*H: break
    f=np.frombuffer(b,np.uint8).reshape(H,W).astype(np.float32)
    if s is None:
        s=np.zeros((H,W),np.float64); s2=np.zeros((H,W),np.float64); back=np.zeros((H,W),np.float64)
    if prev is not None:
        d=f-prev
        if np.abs(d).mean()<0.02: rep+=1; continue
        if prevd is not None:
            # back-and-forth part: this change undoes the last one
            m=(d*prevd)<0
            back+=np.where(m,np.minimum(np.abs(d),np.abs(prevd)),0)
        prevd=d
    s+=f; s2+=f*f; n+=1; prev=f
    bl.append(f[:H//B*B,:W//B*B].reshape(H//B,B,W//B,B).mean((1,3)))
    glob.append(f.mean())
s/=n; sd=np.sqrt(np.maximum(s2/n-s*s,0)); back/=max(n-2,1)
bl=np.array(bl); bsd=bl.std(0)
bd=np.diff(bl,axis=0); bback=np.where(bd[1:]*bd[:-1]<0,np.minimum(abs(bd[1:]),abs(bd[:-1])),0).mean(0)
pb=back[:H//B*B,:W//B*B].reshape(H//B,B,W//B,B).mean((1,3))
g=np.array(glob)
print("frames",n,"repeats",rep,"whole picture min/max %.2f %.2f"%(g.min(),g.max()))
print("pixel back-and-forth: mean %.3f, 99th %.2f"%(back.mean(),np.percentile(back,99)))
print("16px patch back-and-forth: mean %.3f, 99th %.3f   => patch share of pixel flicker %.2f"%(bback.mean(),np.percentile(bback,99),bback.mean()/back.mean()))
print("16px patch spread over time: mean %.2f, 95th %.2f, max %.2f"%(bsd.mean(),np.percentile(bsd,95),bsd.max()))
from PIL import Image
def sv(a,k,nm):
    Image.fromarray(np.clip(a*k,0,255).astype(np.uint8)).resize((1280,int(1280*H/W))).save(os.path.join(out,nm))
sv(s,1,"mean.png"); sv(back,40,"pixel-flicker.png"); sv(np.kron(bsd,np.ones((B,B))),25,"patch-spread.png"); sv(np.kron(bback,np.ones((B,B))),120,"patch-flicker.png")
