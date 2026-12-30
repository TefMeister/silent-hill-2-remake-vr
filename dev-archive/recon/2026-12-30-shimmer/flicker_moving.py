# motion-followed flicker: what a point does that neither its past nor its future frame does
import subprocess, sys, numpy as np, cv2, os
clip,t0,dur,w,h,out=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]),int(sys.argv[5]),sys.argv[6]
vf=(sys.argv[7]+"," if len(sys.argv)>7 else "")+f"scale={w}:{h}:flags=area,format=gray"
raw=subprocess.run(["ffmpeg","-v","error","-ss",t0,"-t",dur,"-i",clip,"-vf",vf,"-f","rawvideo","-"],capture_output=True).stdout
a=np.frombuffer(raw,np.uint8).reshape(-1,h,w)
k=[0]
for i in range(1,len(a)):
    if np.abs(a[i].astype(np.int16)-a[k[-1]]).mean()>0.12: k.append(i)
a=a[k]
cv2.setNumThreads(4)
dis=cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_MEDIUM)
gx,gy=np.meshgrid(np.arange(w,dtype=np.float32),np.arange(h,dtype=np.float32))
def warp(cur,oth):
    f=dis.calc(cur,oth,None)
    return cv2.remap(oth,gx+f[...,0],gy+f[...,1],cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE).astype(np.float32),np.hypot(f[...,0],f[...,1]).mean()
fine=np.zeros((h,w)); patch=np.zeros((h,w)); mean=np.zeros((h,w)); mv=[]; pt=[]; ft=[]; n=0
for i in range(1,len(a)-1):
    c=a[i]; p,m1=warp(c,a[i-1]); q,m2=warp(c,a[i+1]); cf=c.astype(np.float32)
    if max(m1,m2)>25: continue
    d1=cf-p; d2=cf-q
    r=np.where(d1*d2>0,np.sign(d1)*np.minimum(abs(d1),abs(d2)),0)
    lo=cv2.GaussianBlur(r,(0,0),8); hi=r-cv2.GaussianBlur(r,(0,0),2)
    fine+=abs(hi); patch+=abs(lo); mean+=cf; mv.append(m1); pt.append(abs(lo).mean()); ft.append(abs(hi).mean()); n+=1
fine/=n; patch/=n; mean/=n
e=slice(int(h*.06),int(h*.94)),slice(int(w*.06),int(w*.94))
rel=patch[e]/(mean[e]+4)
print(f"{os.path.basename(clip)[:28]:28s} t{t0}+{dur}: game frames {n}, move {np.mean(mv):.1f} px, bright {mean[e].mean():.0f} | FINE mean {fine[e].mean():.3f} 99th {np.percentile(fine[e],99):.2f} | PATCH mean {patch[e].mean():.3f} 99th {np.percentile(patch[e],99):.2f}, share of light mean {rel.mean()*100:.2f} % 99th {np.percentile(rel,99)*100:.1f} % | worst frames patch {np.percentile(pt,95):.2f}")
def sv(x,k): return cv2.resize(np.clip(x*k,0,255).astype(np.uint8),(720,int(720*h/w)))
s=np.hstack([sv(mean,2 if mean.mean()<50 else 1),sv(fine,40),sv(patch,120)])
cv2.imwrite(out,s)
