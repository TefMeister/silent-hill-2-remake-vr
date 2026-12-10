"""tree.py <samples.json> [min %] [frame ms]: the call tree from the thread's root down, branches under min % cut.
Runs of the same non-game module are folded into one line."""
import bisect, collections, json, sys
import rhiprof
starts = rhiprof.pdata_starts(rhiprof.EXE)
data = json.load(open(sys.argv[1])); MIN = float(sys.argv[2]) if len(sys.argv) > 2 else 3.0
FMS = float(sys.argv[3]) if len(sys.argv) > 3 else 0
n = len(data["stacks"])
def key(mod, off):
    if mod.lower().startswith("shproto"):
        i = bisect.bisect_right(starts, off) - 1
        return "game+%#x" % starts[i]
    return mod
root = {}
for st in data["stacks"]:
    path = []
    for mod, off in reversed(st):
        k = key(mod, off)
        if path and path[-1] == k and not k.startswith("game+"): continue
        path.append(k)
    node = root
    for k in path:
        e = node.setdefault(k, [0, {}]); e[0] += 1; node = e[1]
def show(node, depth):
    for k, (c, kids) in sorted(node.items(), key=lambda x: -x[1][0]):
        p = 100.0 * c / n
        if p < MIN: continue
        self_c = c - sum(v[0] for v in kids.values())
        print("%s%5.1f%%%s  %s%s" % ("  " * depth, p, " %5.2fms" % (p * FMS / 100) if FMS else "", k, "   [self %.1f%%]" % (100.0 * self_c / n) if self_c * 100.0 / n >= 1 else ""))
        show(kids, depth + 1)
show(root, 0)
