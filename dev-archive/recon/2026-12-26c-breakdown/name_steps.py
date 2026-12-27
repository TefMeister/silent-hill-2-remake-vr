"""name_steps.py <steps folder> : the card timer's steps WITH NAMES. Reads what steps.py left (as-it-is.tsv and one file
per part switched off) and gives every step the part whose switching-off took the most of its time away (at least a
third of it and 0.03 ms); the rest stay "not named". Prints the table and the sum per part.  [ID SH2-163]  2026-12-27"""
import glob, os, sys
d = sys.argv[1]
base = {}
for line in open(os.path.join(d, "as-it-is.tsv"), encoding="utf-8").read().splitlines()[1:]:
    ms, kind, key, hint = line.split("\t")
    base[key] = [float(ms), kind, hint, "not named", 0.0]
takers = {}   # key -> [(label, saved)] of every part whose switching-off took at least a third of the step (and 0.03 ms) away
for f in sorted(glob.glob(os.path.join(d, "*.tsv"))):
    if os.path.basename(f) == "as-it-is.tsv": continue
    lines = open(f, encoding="utf-8").read().splitlines()
    label = lines[0][2:].split(" | ")[0]
    for line in lines[2:]:
        saved, kind, key, hint, asis, with_ = line.split("\t")
        if key in base and float(saved) >= 0.03 and float(saved) >= float(asis) / 3: takers.setdefault(key, []).append((label, float(saved)))
WHOLE = ("bounce light off", "inner size 58 to 50")   # broad switches: a narrower part that also takes the step away names it better
for key, t in takers.items():
    narrow = [x for x in t if x[0] not in WHOLE]
    pick = max(narrow or [x for x in t if x[0] != "inner size 58 to 50"] or t, key=lambda x: x[1])
    base[key][3], base[key][4] = pick
per = {}
print("%8s  %-4s %-46s %s" % ("ms", "kind", "what it is (the part that takes it away)", "hint"))
for key, (ms, kind, hint, name, _) in sorted(base.items(), key=lambda kv: -kv[1][0]):
    per[name] = per.get(name, 0.0) + ms
    if ms >= 0.03: print("%8.3f  %-4s %-46s %s" % (ms, kind, name[:46], hint))
print("\nper part:")
for name, ms in sorted(per.items(), key=lambda kv: -kv[1]): print("%8.2f  %s" % (ms, name))
print("%8.2f  all timed work" % sum(per.values()))
