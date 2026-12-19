"""histeye.py LIST.tsv [NAME ...] : for every whole frame of a b111 list, which kept picture each view (1st and 2nd
time the name is handed in per frame = left and right eye) is given, per history name. Shows whether a history stays
with its eye from frame to frame or moves between the eyes."""
import sys, collections
NAMES = sys.argv[2:] or ["Lumen.Reflections.SpecularIndirect", "Lumen.ScreenProbeGather.DiffuseIndirect",
                         "Lumen.ScreenProbeGather.NumHistoryFramesAccumulated", "Lumen.DepthHistory", "SceneColor"]
rows = [l.rstrip("\n").split("\t") for l in open(sys.argv[1])][1:]
starts = [i for i, r in enumerate(rows) if r[5] == "SceneDepthZ" and r[6] == "M"]
for f in range(len(starts) - 1):
    fr = rows[starts[f]:starts[f + 1]]
    out = []
    for n in NAMES:
        seen = []
        for r in fr:
            if r[6] == "R" and r[5].startswith(n) and r[7] not in seen: seen.append(r[7])
        out.append("%s: %s" % (n.split(".")[-1][:14], " | ".join(s[-5:] for s in seen)))
    print("frame %2d  " % f + "   ".join(out))
