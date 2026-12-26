"""legs.py <vbhitch tsv> [more tsv ...]: what the long frames of each leg of a walk were made of.

Reads the places file a walk wrote (recon/2026-12-17-loading-hitch/vbhitch.py: wall clock, leg, place) and the mod's
log of the same minutes (the stutter recorder's `hitchlog: long` lines, b196+, and the `alive:` heartbeat for the
number of frames). One line per leg: frames, long frames, their share, the time lost above an ordinary frame, and in
how many of them a graphics program, a picture or buffer, a block of card memory or a part of the world was made.
[ID SH2-064] [ID SH2-049]  Made 2026-12-26 for the first-visit tests of the Oblivion fix's cheap switches.
"""
import datetime, os, re, sys

LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
STAMP = re.compile(r"^\[(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{3})\]")
LONG = re.compile(r"hitchlog: long ([\d.]+) ms \(before it ([\d.]+), ([\d.]+)\); in these three: (\d+) program\(s\) ([\d.]+) ms, "
                  r"(\d+) picture\(s\) or buffer\(s\) ([\d.]+) ms, (\d+) block\(s\) ([\d.]+) ms, (\d+) part\(s\) of the world")
ALIVE = re.compile(r"alive: frame (\d+), ([\d.]+) ms avg")


def log_events(path=LOG):
    longs, alive = [], []
    with open(path, "r", errors="replace") as f:
        for line in f:
            m = STAMP.match(line)
            if not m: continue
            t = datetime.datetime.strptime(m.group(1), "%Y-%m-%d %H:%M:%S.%f").timestamp()
            h = LONG.search(line)
            if h:
                g = h.groups()
                longs.append(dict(t=t, ms=float(g[0]), prog=int(g[3]), prog_ms=float(g[4]), pic=int(g[5]), pic_ms=float(g[6]),
                                  block=int(g[7]), block_ms=float(g[8]), parts=int(g[9])))
                continue
            a = ALIVE.search(line)
            if a: alive.append((t, int(a.group(1)), float(a.group(2))))
    return longs, alive


def legs_of(tsv):
    spans = {}
    with open(tsv) as f:
        next(f)
        for row in f:
            c = row.rstrip("\n").split("\t")
            t, leg = float(c[0]), c[2]
            a, b = spans.get(leg, (t, t))
            spans[leg] = (min(a, t), max(b, t))
    return sorted(spans.items(), key=lambda kv: kv[1][0])


def frames_between(alive, t0, t1):
    """frames shown in the span, from the heartbeat's own frame counter (one line every 5 s, so about 3 % rough)"""
    near = lambda t: min(alive, key=lambda a: abs(a[0] - t))
    a, b = near(t0), near(t1)
    if b[0] <= a[0]: return 0, float("nan")
    rate = (b[1] - a[1]) / (b[0] - a[0])
    inside = [x[2] for x in alive if t0 <= x[0] <= t1 + 5]
    return int(rate * (t1 - t0)), (sum(inside) / len(inside) if inside else float("nan"))


def report(tsv, ordinary_ms=11.1):   # ordinary_ms: "lost" counts what a long frame took beyond this
    longs, alive = log_events()
    print(os.path.basename(tsv))
    print("  leg        frames  long   share  lost ms  worst | long frames with: program  picture/buffer  block  world part | ms in programs  pictures")
    total = dict(frames=0, n=0, lost=0.0)
    for leg, (t0, t1) in legs_of(tsv):
        mine = [l for l in longs if t0 <= l["t"] <= t1 + 0.5]
        frames, avg = frames_between(alive, t0, t1)
        lost = sum(l["ms"] - ordinary_ms for l in mine)
        n = len(mine)
        print("  %-9s %7d %5d %6.2f%% %8.0f %6.1f | over 20 ms: %3d, over 30 ms: %3d | %9d %15d %6d %11d | %14.1f %9.1f   (avg frame %.1f ms)" % (
            leg, frames, n, 100.0 * n / frames if frames else 0.0, lost, max([l["ms"] for l in mine] or [0.0]),
            sum(1 for l in mine if l["ms"] >= 20.0), sum(1 for l in mine if l["ms"] >= 30.0),
            sum(1 for l in mine if l["prog"]), sum(1 for l in mine if l["pic"]), sum(1 for l in mine if l["block"]),
            sum(1 for l in mine if l["parts"]), sum(l["prog_ms"] for l in mine), sum(l["pic_ms"] for l in mine), avg))
        total["frames"] += frames; total["n"] += n; total["lost"] += lost
    print("  all       %7d %5d %6.2f%% %8.0f" % (total["frames"], total["n"],
                                                 100.0 * total["n"] / total["frames"] if total["frames"] else 0.0, total["lost"]))


if __name__ == "__main__":
    nums = [a for a in sys.argv[1:] if a.replace(".", "").isdigit()]
    for t in sys.argv[1:]:
        if t not in nums: report(t, float(nums[0]) if nums else 11.1)
