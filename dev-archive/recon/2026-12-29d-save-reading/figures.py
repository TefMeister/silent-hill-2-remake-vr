"""figures.py <body.bin> ...: every enemy FIGURE the save holds (class name ending _CH_C / _CH_FW_C ...), its health, its place."""
import sys,re,os,struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from spawners import rows, fstr
def num(b,name,s,e,t=b'FloatProperty',f='<f'):
    k=struct.pack('<i',len(name)+1)+name.encode()+b'\0'+struct.pack('<i',len(t)+1)+t+b'\0'
    i=b.find(k,s,e)
    return None if i<0 else struct.unpack_from(f,b,i+len(k)+9)[0]
def boo(b,name,s,e):
    t=b'BoolProperty'; k=struct.pack('<i',len(name)+1)+name.encode()+b'\0'+struct.pack('<i',len(t)+1)+t+b'\0'
    i=b.find(k,s,e); return None if i<0 else b[i+len(k)+8]
for f in (sys.argv[1:] if __name__ == "__main__" else []):
    b=open(f,'rb').read(); r=rows(b); e=r[1] if r else 0
    m=[x for x in re.finditer(rb'(/Game/Game/AI/[\x20-\x7e]+)\0(....)([\x20-\x7e]+_C)\0\0\0\0\0',b,re.S)]
    print('==',os.path.basename(f),'list ends',e,'records',int.from_bytes(b[e:e+4],'little'))
    for i,x in enumerate(m):
        s=x.start(); en=m[i+1].start() if i+1<len(m) else len(b)
        g=b[s-21:s-5].hex() if s>25 else ''
        print('  @%d %-28s %s  health %s / %s  dead-ish %s'%(s,x.group(3).decode(),'before-list' if s<e else 'after-list ',num(b,'_Health',s,en),num(b,'_MaxHealth',s,en),{k:boo(b,k,s,en) for k in ('_Dead','_IsDead','bIsDead','_Immortal','IsDead')if boo(b,k,s,en) is not None}))
