"""after_list.py <body.bin>: names of the figures and of every stored field after the spawner list (the figures' own records)."""
import sys,re,os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from spawners import rows
b=open(sys.argv[1],'rb').read(); r=rows(b); e=r[1]
print('list ends',e,'body ends',len(b),'count after',int.from_bytes(b[e:e+4],'little'))
known={bytes.fromhex(g):(''.join(map(str,f)),pk.split('/')[-1],ob[16:]) for g,f,t,pk,ob in r[2]}
last=None
for m in re.finditer(rb'[\x20-\x7e]{3,}',b[e:]):
    s=m.group().decode()
    if s.endswith('Property') or s in ('None','GameplayTagContainer','GameplayTag'): continue
    pre=b[e+m.start()-20:e+m.start()-4]
    mark=known.get(pre) or known.get(b[e+m.start()-21:e+m.start()-5])
    print(e+m.start(), s[:110], '   <== guid of row %s'%(mark,) if mark else '')
