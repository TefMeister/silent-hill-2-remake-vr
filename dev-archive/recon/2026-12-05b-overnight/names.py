import re, sys
exe = sys.argv[1]
pat = re.compile(sys.argv[2].encode(), re.I)
data = open(exe, 'rb').read()
seen = set()
# ASCII/UTF-8 identifiers
for m in re.finditer(rb'[A-Za-z_][A-Za-z0-9_]{3,80}', data):
    s = m.group()
    if pat.search(s) and s not in seen:
        seen.add(s)
# UTF-16 identifiers
for m in re.finditer(rb'(?:[A-Za-z0-9_]\x00){4,80}', data):
    s = m.group().decode('utf-16le').encode()
    if pat.search(s) and s not in seen:
        seen.add(s)
for s in sorted(seen):
    print(s.decode())
