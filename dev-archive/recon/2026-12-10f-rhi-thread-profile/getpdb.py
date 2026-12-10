"""getpdb.py <dll> <out folder>: fetch the dll's public symbol file from Microsoft's symbol server (by the id in the
dll's own debug record; nothing about this PC is sent)."""
import os, struct, sys, urllib.request

dll, out = sys.argv[1], sys.argv[2]
d = open(dll, "rb").read()
i = d.find(b"RSDS")
while i >= 0:
    guid = d[i + 4:i + 20]; age = struct.unpack_from("<I", d, i + 20)[0]
    name = d[i + 24:d.index(b"\0", i + 24)].decode(errors="replace")
    if name.lower().endswith(".pdb"): break
    i = d.find(b"RSDS", i + 4)
a, b, c = struct.unpack_from("<IHH", guid)
key = "%08X%04X%04X%s%X" % (a, b, c, guid[8:].hex().upper(), age)
base = os.path.basename(name)
url = "https://msdl.microsoft.com/download/symbols/%s/%s/%s" % (base, key, base)
os.makedirs(out, exist_ok=True)
dst = os.path.join(out, base)
req = urllib.request.Request(url, headers={"User-Agent": "Microsoft-Symbol-Server/10.0.0.0"})
open(dst, "wb").write(urllib.request.urlopen(req, timeout=120).read())
print(base, key, os.path.getsize(dst), "bytes")
