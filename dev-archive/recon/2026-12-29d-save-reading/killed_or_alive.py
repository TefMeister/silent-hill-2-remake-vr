"""killed_or_alive.py <body.bin>: joins the save's three lists: spawner rows (active / auto / _Spawned) x the manager's
figure rows (figure guid twice, controller guid, spawner guid) x the stored figures (health). One table: _Spawned against health."""
import sys,re,os,struct,collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from spawners import rows
from figures import num
b=open(sys.argv[1],'rb').read(); q,e,R=rows(b)
row={bytes.fromhex(g):(f,pk.split('/')[-1],ob[16:]) for g,f,t,pk,ob in R}
m=[x for x in re.finditer(rb'(/Game/Game/AI/[\x20-\x7e]+)\0(....)([\x20-\x7e]+_C)\0\0\0\0\0',b,re.S) if x.start()>e]
fig={}
for i,x in enumerate(m):
    s=x.start(); en=m[i+1].start() if i+1<len(m) else len(b); g=b[s-20:s-4]
    fig[g]=(x.group(3).decode(),num(b,'_Health',s,en))
sec=b[b.find(b'SaiSpawnerManager\0'):q]
# every place where a guid stands twice in a row = a figure row; 32 bytes on = controller, 48 = spawner
seen=[]
for i in range(0,len(sec)-64):
    g=sec[i:i+16]
    if g==sec[i+16:i+32] and len(set(g))>8: seen.append((g,sec[i+32:i+48],sec[i+48:i+64],sec[i+64:i+84]))
print('figure rows',len(seen),' stored figures/controllers',len(fig))
tab=collections.Counter()
by=collections.defaultdict(list)
for g,a,s,x in seen:
    r=row.get(s); f=fig.get(g); c=fig.get(a)
    by[s].append((f,c))
    st=r[0][2] if r else 'no row'
    h='no figure stored' if not f else ('health<=0' if f[1] is not None and f[1]<=0 else 'health>0')
    tab[(st,h,'controller stored' if c else 'no controller')]+=1
    if len(sys.argv)>2: print(st,r and r[1:],f,c and c[0],x.hex())
for k,v in sorted(tab.items(),key=str): print(k,v)
print('rows by _Spawned, and how many of them have a figure row:')
for n in sorted({f[2] for g,f,*_ in R}): 
    L=[bytes.fromhex(g) for g,f,*_ in R if f[2]==n]; print('  _Spawned',n,'rows',len(L),'with figure row',sum(1 for g in L if g in by))
