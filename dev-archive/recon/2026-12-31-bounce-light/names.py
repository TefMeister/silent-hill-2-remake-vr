"""names.py <prefix> [<prefix> ...] : every UTF-16 string in the game's program file that starts with a prefix, and for each
the code places that point at it, with the function each place is in. Sorted by function, so one function's pictures stand together."""
import sys

import pe

rows = []
for prefix in sys.argv[1:]:
    found = pe.find_wide(prefix)
    r = pe.refs([v for v, _ in found])
    for v, text in found:
        if not r[v]:
            rows.append((0, 0, v, text))
        for at in r[v]:
            rows.append((pe.primary(at) or 0, at, v, text))
rows.sort()
last = None
for fn, at, v, text in rows:
    if fn != last:
        print("\nfunction %x" % fn)
        last = fn
    print("  %x  -> %x  %s" % (at, v, text))
