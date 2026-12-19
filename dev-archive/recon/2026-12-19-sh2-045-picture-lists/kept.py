"""kept.py LIST.tsv [--all] : one whole frame of a b111 list (from one made SceneDepthZ to the next), showing every
handed-in picture (R), every picture made without the making function (T alone), and every picture 3264 tall, in
order, with the picture's address (R) so the same kept picture can be followed between lists."""
import sys
rows = [l.rstrip("\n").split("\t") for l in open(sys.argv[1])][1:]
starts = [i for i, r in enumerate(rows) if r[5] == "SceneDepthZ" and r[6] == "M"]
a, b = starts[1], starts[2]
fr = rows[a:b]
print("frames:", len(starts), "| lines in one frame:", len(fr))
prev = None
for i, r in enumerate(fr):
    kind = r[6]
    alone = kind == "T" and (prev is None or prev[6] not in ("M", "R") or prev[5] != r[5])
    tall = r[3] == "3264"
    if kind == "R" or alone or tall or "--all" in sys.argv:
        tag = "T-alone" if alone else kind
        extra = ("pic %s tex %s" % (r[7], r[8])) if kind == "R" else ""
        print("%5d %-7s %-5s x %-5s %-44s %s" % (i, tag, r[2], r[3], r[5][:44], extra))
    prev = r
