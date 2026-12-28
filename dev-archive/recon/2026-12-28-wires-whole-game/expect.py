# what the mod's own count of wires near James should have been, from the level files, beside what it logged
#   python expect.py <the mod's log.txt> <places-static.txt> [from HH:MM:SS]
# places-static.txt = `wiremesh.exe places <paks> <usmap> <out> _Static` (kept beside the wire table, not in the repo: the game's data)
import re,math,sys,os,collections
S=os.path.dirname(os.path.abspath(__file__))
prof=os.path.join(os.environ['APPDATA'],'UnrealVRMod','SHProto-Win64-Shipping','sh2vr_wirespans.txt')
tab=collections.defaultdict(list);cur=None
for l in open(prof):
    p=l.split()
    if not p: continue
    if p[0]=='mesh': cur=p[1]
    elif p[0]=='s': tab[cur].append(tuple(map(float,p[1:10])))
def axes(p,y,r):
    p,y,r=map(math.radians,(p,y,r));sp,cp,sy,cy,sr,cr=math.sin(p),math.cos(p),math.sin(y),math.cos(y),math.sin(r),math.cos(r)
    return (cp*cy,cp*sy,sp),(sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp),(-(cr*sp*cy+sr*sy),cy*sr-cr*sp*sy,cr*cp)
spans=[];missing=collections.Counter();n=0;seen=set()
for l in open(sys.argv[2],encoding='utf-8'):
    if l.startswith('#'): continue
    lev,typ,act,mesh,loc,rot,sc,inst=l.rstrip('\n').split('|')
    m=mesh.split('.')[-1]
    if m not in tab:
        if 'CableConnect' in m: missing[m]+=1
        continue
    key=(m,)+tuple(round(float(v)/4) for v in loc.split())+(rot,)
    if key in seen: continue   # the same cable placed twice in the level files: the mod leaves the twin out too (b206)
    seen.add(key); n+=1
    at=tuple(map(float,loc.split()));ax=axes(*map(float,rot.split()));s=tuple(map(float,sc.split()))
    def W(p): return tuple(at[i]+sum(ax[k][i]*p[k]*s[k] for k in range(3)) for i in range(3))
    for t in tab[m]: spans.append((lev,m,W(t[0:3]),W(t[3:6])))
print(n,'cable pieces placed in the levels;',len(spans),'spans;',sum(missing.values()),'without a table entry:',list(missing)[:8])
def near(j,r=8000):
    c=collections.Counter()
    for lev,m,a,b in spans:
        d=math.dist([(a[i]+b[i])/2 for i in range(3)],j)-math.dist(a,b)/2
        if d<r: c[lev]+=1
    return c
if __name__=='__main__':
    log=open(sys.argv[1],encoding='utf-8',errors='replace');j=None;last=0;cnt=None;loaded=None
    for l in log:
        t=l[12:20]
        m=re.search(r'place: James at (-?\d+) (-?\d+) (-?\d+)',l)
        if m: j=tuple(map(int,m.groups()))
        m=re.search(r'wirepaint: (\d+) spans handed to the pass \((\d+) within.*, (\d+) cables',l)
        if m: cnt=int(m.group(2));loaded=int(m.group(3))
        m=re.search(r'newly loaded cables.*\((\d+) cables',l) or re.search(r'cables laid in the world.*?; (\d+) loaded',l)
        if m: loaded=int(m.group(1))
        sec=int(t[:2])*3600+int(t[3:5])*60+int(t[6:8]) if t[2:3]==':' else 0
        if j and j!=(0,0,0) and 'place: James' in l and sec-last>=30 and t>=(sys.argv[3] if len(sys.argv)>3 else ''):
            last=sec;c=near(j);print(t,j,'mod counted',cnt,'of',loaded,'cables | should be',sum(c.values()),dict((k.replace('Lv_','').replace('_Static',''),v) for k,v in c.items()))
