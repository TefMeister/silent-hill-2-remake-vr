"""cvnames.py <prefix> ...: console setting names in the game's program file that start with a prefix (UTF-16 text)."""
import re, sys, mmap
EXE = r"C:\Steam\steamapps\common\SILENT HILL 2\SHProto\Binaries\Win64\SHProto-Win64-Shipping.exe"
with open(EXE, "rb") as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    for pre in sys.argv[1:]:
        pat = re.compile(b"".join(bytes([c, 0]) for c in pre.encode()) + b"(?:[A-Za-z0-9_.]\x00){1,60}")
        names = sorted(set(m.group(0).decode("utf-16-le") for m in pat.finditer(mm)))
        print(pre, len(names)); print("  " + "\n  ".join(names))
