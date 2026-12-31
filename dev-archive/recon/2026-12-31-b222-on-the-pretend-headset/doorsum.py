"""doorsum.py <text file with shimrun lines> : the door test's passes by state. [ID SH2-082]
Each line as the batch prints it: "round <n> <state> ... 1: bright a % dark b % worst c % | 6: ... | 12: ... | 24: ... | 47: ...".
For each state: how many passes, the mean and the median of "too bright" in picture 1, 6, 24, and, against the "0" pass of the SAME round,
in how many rounds the state was worse in picture 1 and in picture 24 (a tie counts for neither). Reads only."""
import re
import statistics
import sys

rows = {}
for line in open(sys.argv[1], encoding="utf-8", errors="replace"):
    m = re.match(r"round (\d+) (\S+)\s", line)
    b = re.findall(r"(\d+): bright\s+([\d.]+) % dark\s+([\d.]+) %", line)
    if not m or len(b) < 4:
        continue
    d = {int(k): (float(x), float(y)) for k, x, y in b}
    rows.setdefault(m.group(2), {})[int(m.group(1))] = d
off = rows.get("0", {})
print("%-36s %3s | picture 1 mean / median | picture 6 | picture 24 | worse than off in picture 1 | in picture 24 | DARK picture 1 mean" % ("state", "n"))
for st, by in rows.items():
    v1 = [d[1][0] for d in by.values()]
    v6 = [d[6][0] for d in by.values()]
    v24 = [d[24][0] for d in by.values()]
    dk = [d[1][1] for d in by.values()]
    w1 = sum(1 for r, d in by.items() if r in off and d[1][0] > off[r][1][0])
    l1 = sum(1 for r, d in by.items() if r in off and d[1][0] < off[r][1][0])
    w24 = sum(1 for r, d in by.items() if r in off and d[24][0] > off[r][24][0] + 0.2)
    l24 = sum(1 for r, d in by.items() if r in off and d[24][0] < off[r][24][0] - 0.2)
    print("%-36s %3d | %5.2f / %5.2f          | %5.2f     | %5.2f      | %2d worse, %2d better        | %2d, %2d        | %5.2f" % (
        st, len(v1), statistics.fmean(v1), statistics.median(v1), statistics.fmean(v6), statistics.fmean(v24), w1, l1, w24, l24, statistics.fmean(dk)))
