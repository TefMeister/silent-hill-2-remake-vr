# which wires can show in a puddle near James, and how many of them the nearest-160 rule throws away
import sys,os,math,re,random
S=os.path.dirname(os.path.abspath(__file__))
sys.argv=['x','-','places-static.txt']
exec(open(os.path.join(S,'expect.py')).read().split("if __name__")[0])
EYE=170.
def mids(a,b): return [tuple(a[i]+(b[i]-a[i])*u for i in range(3)) for u in (0,.25,.5,.75,1)]
def look(j,cap=160,R=8000):
    rows=[]
    for k,(lev,m,a,b) in enumerate(spans):
        d=math.dist([(a[i]+b[i])/2 for i in range(3)],j)-math.dist(a,b)/2
        if d>=R: continue
        # the puddle (on James's ground) nearest to James that shows a piece of it
        p=min((math.hypot(q[0]-j[0],q[1]-j[1])*EYE/(EYE+max(q[2]-(j[2]-85),1.)) for q in mids(a,b)))
        rows.append((d,p))
    rows.sort(); near=rows[:cap]
    allp=[r for r in rows if r[1]<1000]; lost=[r for r in rows[cap:] if r[1]<1000]
    return len(rows),near[-1][0]/100 if near else 0,len(allp),len(lost),min([r[1]/100 for r in rows[cap:]],default=0)
log=open(r'D:/Lanes Gold Digger/silent-hill-2-remake-vr/logs/2026-12-26_17-41-00_PC1_log.txt',encoding='utf-8',errors='replace')
seen=set()
for l in log:
    m=re.search(r'place: James at (-?\d+) (-?\d+) (-?\d+)',l)
    if not m: continue
    j=tuple(map(int,m.groups())); c=(j[0]//2500,j[1]//2500)
    if j==(0,0,0) or c in seen: continue
    seen.add(c); n,far,want,lost,first=look(j)
    print('%s %-24s within 80 m %3d | the 160th is %4.0f m away | could show in a puddle under 10 m: %3d, thrown away %3d (nearest such puddle %.1f m)'%(l[12:20],j,n,far,want,lost,first))
