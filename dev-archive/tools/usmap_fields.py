"""usmap_fields.py -- look up the game's class and field names with no game running (2026-12-25).

Reads the mappings file (.usmap) dumped live by the connector on 2026-12-21. Not in this repo: give its place in
SH2_USMAP, or as the first argument when it ends in .usmap.

    usmap_fields.py CutscenePlayer              every field of a class (its own)
    usmap_fields.py CutscenePlayer.skip         fields with "skip" in the name, base classes too
    usmap_fields.py ?Skip                       classes with "skip" in the name
"""
import os
import struct,sys
FILE=sys.argv.pop(1) if len(sys.argv)>1 and sys.argv[1].endswith('.usmap') else os.environ.get('SH2_USMAP','')
if not os.path.isfile(FILE): raise SystemExit('no mappings file: set SH2_USMAP or give it as the first argument')
d=open(FILE,'rb').read()
magic,ver=struct.unpack_from('<HB',d,0); o=3
if ver>=1:
    hv=struct.unpack_from('<i',d,o)[0]; o+=4
    if hv:
        o+=8; n=struct.unpack_from('<i',d,o)[0]; o+=4+20*n+4
comp,cs,ds=struct.unpack_from('<BII',d,o); o+=9
b=d[o:o+cs]
if comp==1: raise SystemExit('oodle')
if comp==2: import brotli; b=brotli.decompress(b)
if comp==3: import zstandard; b=zstandard.ZstdDecompressor().decompress(b,max_output_size=ds)
p=0
def rd(f):
    global p
    v=struct.unpack_from('<'+f,b,p); p+=struct.calcsize('<'+f); return v[0]
N=[]
for _ in range(rd('I')):
    l=rd('H') if ver>=2 else rd('B'); N.append(b[p:p+l].decode('latin1')); p+=l
name=lambda:(lambda i:None if i==0xffffffff else N[i])(rd('I'))
for _ in range(rd('I')):
    name(); c=rd('H') if ver>=3 else rd('B')
    for _ in range(c):
        if ver>=4: rd('Q')
        name()
T='Byte Bool Int Float Object Name Delegate Double Array Struct Str Text Interface MulticastDelegate WeakObject LazyObject AssetObject SoftObject UInt64 UInt32 UInt16 Int64 Int16 Int8 Map Set Enum FieldPath Optional Utf8Str AnsiStr'.split()
def ty():
    t=rd('B'); n=T[t] if t<len(T) else 'Unknown'
    if n=='Enum': i=ty(); return 'Enum:'+str(name())
    if n=='Struct': return 'Struct:'+str(name())
    if n in('Set','Array','Optional'): return n+'<'+ty()+'>'
    if n=='Map': a=ty(); return 'Map<'+a+','+ty()+'>'
    return n
S={}
for _ in range(rd('I')):
    n=name(); s=name(); rd('H'); c=rd('H'); P=[]
    for _ in range(c): rd('H'); ad=rd('B'); pn=name(); P.append((pn,ty(),ad))
    S[n]=(s,P)
if __name__=='__main__':
    print('classes and structs',len(S))
    for q in sys.argv[1:]:
        if q.startswith('?'):
            print(q,[k for k in S if q[1:].lower() in k.lower()][:40]); continue
        k,_,f=q.partition('.')
        if k not in S: print(q,'NOT THERE'); continue
        c=k; hit=False
        while c in S:
            for x in S[c][1]:
                if not f or f.lower() in x[0].lower(): print(f'{k} [{c}] {x[0]}: {x[1]}'); hit=True
            if not f: break
            c=S[c][0]
        if not hit: print(q,'no such field (super',S[k][0],')')
