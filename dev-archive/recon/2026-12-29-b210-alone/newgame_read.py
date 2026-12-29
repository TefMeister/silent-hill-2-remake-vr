"""newgame_read.py <log.txt>: what one New Game's log says about the two crashes: load screen -> first cut, whether shadows.cpp
touched the body before the first cut, when it was let go again. [ID SH2-142]
The crash address: crash_top.py."""
import re, sys
def sec(l): h, m, s = l[12:24].split(":"); return int(h) * 3600 + int(m) * 60 + float(s)
came = cut = None; before = after = 0; held = free = None
for l in open(sys.argv[1], errors="replace"):
    if not re.match(r"\[\d{4}-", l): continue
    if "loadscreen: the load screen came" in l: came, cut, before, after, held, free = sec(l), None, 0, 0, None, None
    elif came and cut is None and "camera cut" in l: cut = sec(l)
    elif came and "shadows: body fix" in l:
        if cut is None: before += 1
        else: after += 1
    elif came and "left alone" in l and "shadows:" in l and held is None: held = sec(l)
    elif came and "may be touched again" in l and free is None: free = sec(l)
f = lambda a, b: "-" if a is None or b is None else "%.1f s" % (a - b)
print("   load screen -> first cut %s | body fixes before the cut %d, after %d | left alone at %s, free again %s after the cut" % (f(cut, came), before, after, f(held, came), f(free, cut)))
