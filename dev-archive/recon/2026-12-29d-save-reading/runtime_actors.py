"""runtime_actors.py <body.bin>: the actors the save makes anew at a load (made at run time): class, level, guid."""
import sys,re,os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from spawners import rows
b=open(sys.argv[1],'rb').read(); r=rows(b); e=r[0] if r else len(b)
for x in re.finditer(rb"(/Game/[\x20-\x7e]+)\0(....)([\x20-\x7e]+_C)\0\0{8}(....)([\x20-\x7e]+)\0", b[:e], re.S):
    p=x.end(); print(x.start(), x.group(3).decode(), "| level", x.group(5).decode(), "| guid", b[p:p+16].hex())
