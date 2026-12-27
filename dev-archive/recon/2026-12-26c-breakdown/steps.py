"""steps.py <out folder> "label: name=value name=value" ...        [ID SH2-163] [ID SH2-168]  2026-12-27

NAMES for the card timer's steps (the plugin's gputimer, b200+: sh2vr_gputimer.tsv in the profile, one row per kind of
step with its ms a frame). The steps have no names in this game; a step is named by what makes it vanish or shrink:
for each test, the table as it is (A), the settings switched (through sh2vr_devcvars.txt, as cvar_ab.py does), the table
with them (B), the old values back, the table again (A2). Written per test: <out>/<label>.tsv with every step whose time
moved, biggest first (key, hint, as it is, with it, the change), and <out>/as-it-is.tsv (the whole table, mean of all A's).
Each table = the mean of TABLES consecutive reports (2 s each) after a settle.
The game must be in play, standing still, with the timer's switch file there (this puts it there and takes it away).
Stops with a loud line when James loses health. Reads and switches only; the dev settings file is put back byte for byte."""
import os, re, sys, time

HERE = os.path.dirname(os.path.abspath(__file__)); RECON = os.path.dirname(HERE); DEV = os.path.dirname(RECON)
sys.path.insert(0, os.path.join(DEV, "tools", "optimiser"))
for d in ("2026-12-10d-less-to-draw", "2026-12-03b-graded-bar"):
    sys.path.insert(0, os.path.join(RECON, d))
import cvar_ab as ab
import measure as m

TSV = os.path.join(ab.PROFILE, "sh2vr_gputimer.tsv")
SWITCH = os.path.join(ab.PROFILE, "sh2vr_gputimer.txt")
SETTLE_S, TABLES = 5, 4


def one_table():
    """{key: (kind, ms, segments, hint)} of the newest report, waiting for a report newer than the last one read"""
    t0 = time.time(); seen = one_table.seen
    while time.time() - t0 < 20:
        try:
            mt = os.path.getmtime(TSV)
        except OSError:
            mt = 0
        if mt > seen:
            time.sleep(0.15)   # the plugin writes the file in one go; a moment for it to be whole
            rows = {}
            with open(TSV, encoding="utf-8", errors="replace") as f:
                for line in f:
                    p = line.rstrip("\n").split("\t")
                    if len(p) >= 5 and p[0] in ("D", "C", "I"):
                        rows[p[1]] = (p[0], float(p[2]), float(p[3]), p[4])
            one_table.seen = mt
            return rows
        time.sleep(0.2)
    raise SystemExit("NO TABLE FROM THE TIMER in 20 s: is the build b200 or later, is the switch file read?")
one_table.seen = 0.0


def table():
    time.sleep(SETTLE_S)
    mark = os.path.getsize(ab.LOG)
    one_table()   # the report that was under way during the settle: thrown away
    acc = {}
    for _ in range(TABLES):
        for k, (kind, ms, seg, hint) in one_table().items():
            a = acc.setdefault(k, [kind, 0.0, 0.0, hint]); a[1] += ms / TABLES; a[2] += seg / TABLES; a[3] = hint
    m.check(ab.log_from(mark))
    return acc


def total(t): return sum(v[1] for v in t.values())


def main():
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    own = ab.own_lines()
    had_switch = os.path.exists(SWITCH)
    open(SWITCH, "a").close()
    base_sum, base_n = {}, 0
    try:
        time.sleep(4)   # the plugin looks for the switch every 2 s
        for spec in sys.argv[2:]:
            label, _, rest = spec.rpartition(": ")
            settings = dict(p.split("=", 1) for p in rest.split())
            a = table()
            before, missing = ab.apply(own, settings)
            b = table()
            ab.apply(own, before)
            a2 = table()
            keys = set(a) | set(b) | set(a2)
            rows = []
            for k in keys:
                asis = (a.get(k, [0, 0.0])[1] + a2.get(k, [0, 0.0])[1]) / 2
                with_ = b.get(k, [0, 0.0])[1]
                src = a.get(k) or a2.get(k) or b.get(k)
                rows.append((asis - with_, k, src[0], src[3], asis, with_))
                s = base_sum.setdefault(k, [src[0], 0.0, src[3]]); s[1] += asis
            base_n += 1
            rows.sort(key=lambda r: -abs(r[0]))
            name = re.sub(r"[^a-z0-9]+", "-", label.strip().lower()).strip("-")
            with open(os.path.join(out, name + ".tsv"), "w", encoding="utf-8") as f:
                f.write("# %s | %s | timed work as it is %.2f ms, with it %.2f ms%s\n" % (label.strip(), rest.strip(), (total(a) + total(a2)) / 2, total(b),
                                                                                      (" | NOT IN THIS BUILD: " + " ".join(missing)) if missing else ""))
                f.write("saved ms\tkind\tkey\thint\tas it is\twith it\n")
                for d, k, kind, hint, asis, with_ in rows:
                    if abs(d) >= 0.02: f.write("%.3f\t%s\t%s\t%s\t%.3f\t%.3f\n" % (d, kind, k, hint, asis, with_))
            top = "; ".join("%s %s %+.2f" % (r[2], r[3][:38], r[0]) for r in rows[:4])
            print("%-40s timed work %.2f -> %.2f ms | moved most: %s" % (label.strip()[:40], (total(a) + total(a2)) / 2, total(b), top), flush=True)
        if base_n:
            with open(os.path.join(out, "as-it-is.tsv"), "w", encoding="utf-8") as f:
                f.write("ms a frame\tkind\tkey\thint\n")
                for k, (kind, ms, hint) in sorted(base_sum.items(), key=lambda kv: -kv[1][1]):
                    f.write("%.3f\t%s\t%s\t%s\n" % (ms / base_n, kind, k, hint))
    finally:
        ab.put_back(own)
        if not had_switch:
            try: os.remove(SWITCH)
            except OSError: pass


if __name__ == "__main__":
    main()
