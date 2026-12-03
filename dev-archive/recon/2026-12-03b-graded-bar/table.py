"""table.py <series.tsv> [...]: the series' clips sorted into distance bins by where the enemy REALLY was (the mean of the
   clip's two ends), only clips in which it really moved (real motion >= MOTION), and the odd pixels counted PER UNIT OF
   REAL MOTION (x 1000): the enemy does not move the same in every clip, and "odd" rises with how much it moves, so
   the plain mean compares walks, not settings. Voided clips (paused, the PC used, no runs) never count."""
import sys, csv, collections
import numpy as np
MOTION = 2.0
BINS = [("in the face, under 1.5 m", 0, 1.5), ("1.5 to 3 m", 1.5, 3.0), ("3 to 5.5 m", 3.0, 5.5), ("5.5 to 9 m", 5.5, 9.0)]
rows = []
for f in sys.argv[1:]:
    for r in csv.DictReader(open(f), delimiter="\t"):
        if not r["odd"] or any(w in r["why"] for w in ("paused", "PC was used", "no runs", "no enemy")): continue
        rows.append((0.5 * (float(r["start_m"]) + float(r["end_m"])), r["setting"], float(r["odd"]), float(r["carried"]), float(r["rest"]), float(r["motion"])))
res = collections.defaultdict(list); slow = collections.Counter()
for d, s, odd, car, rest, mot in rows:
    for name, lo, hi in BINS:
        if lo <= d < hi:
            if mot >= MOTION: res[(name, s)].append((odd / mot * 1000.0, car, rest, mot, odd))
            else: slow[(name, s)] += 1
sets = sorted({s for _, s, *_ in rows})
print("%-26s %-12s %2s  %-28s %-8s %-7s %-7s %s" % ("where the enemy was", "setting", "n", "odd per motion x1000 (min..max)", "carried", "rest", "motion", "hardly moving, left out"))
for name, lo, hi in BINS:
    for s in sets:
        r = np.array(res.get((name, s), []))
        if len(r): print("%-26s %-12s %2d  %5.1f (%4.1f .. %4.1f)           %.2f     %.3f   %.1f     %d" % (name, s, len(r), r[:, 0].mean(), r[:, 0].min(), r[:, 0].max(), np.nanmean(r[:, 1]), r[:, 2].mean(), r[:, 3].mean(), slow[(name, s)]))
        elif slow[(name, s)]: print("%-26s %-12s  0  -                                                         %d" % (name, s, slow[(name, s)]))
