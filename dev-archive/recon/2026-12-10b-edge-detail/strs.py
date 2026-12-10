"""strs.py <exe> <regex> [...] : every UTF-16 and ASCII string in the file matching any regex (case-insensitive), with file offset."""
import sys, re
data = open(sys.argv[1], "rb").read()
pats = [re.compile(p, re.I) for p in sys.argv[2:]]
seen = set()
for m in re.finditer(rb"(?:[\x20-\x7e]\x00){4,}", data):
    s = m.group().decode("utf-16-le")
    if any(p.search(s) for p in pats) and s not in seen:
        seen.add(s); print("W %08x %s" % (m.start(), s[:300]))
for m in re.finditer(rb"[\x20-\x7e]{6,}", data):
    s = m.group().decode("ascii")
    if any(p.search(s) for p in pats) and s not in seen:
        seen.add(s); print("A %08x %s" % (m.start(), s[:300]))
