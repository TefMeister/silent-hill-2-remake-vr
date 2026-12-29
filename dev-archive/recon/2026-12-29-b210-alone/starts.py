"""starts.py [YYYY-MM-DD] [HH:MM from]   every kept log of a day: how long the start ran, and what our two crash guards said. [ID SH2-145, SH2-142]
A start counts for SH2-145 once it ran more than 135 s after the injector's log began (the crash came at 124 to 125 s, 9 of 9;
that is 150 s after the start itself)."""
import datetime, glob, os, re, sys
day = sys.argv[1] if len(sys.argv) > 1 else datetime.date.today().isoformat(); frm = sys.argv[2] if len(sys.argv) > 2 else "00:00"
past = n = 0
for f in sorted(glob.glob("D:/Lanes Gold Digger/silent-hill-2-remake-vr/logs/%s_*_log.txt" % day)):
    if os.path.basename(f)[11:16].replace("-", ":") < frm: continue
    s = open(f, encoding="utf-8", errors="replace").read(); t = re.findall(r"^\[(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d)", s, re.M)
    if len(t) < 2: continue
    a, z = (datetime.datetime.fromisoformat(x) for x in (t[0], t[-1])); secs = int((z - a).total_seconds()); n += 1; past += secs > 135
    say = lambda p: len(re.findall(p, s))
    print("%s  %5d s %s  nobody to ask %d, walked past %d, crash lines %d" % (t[0][11:], secs, "past" if secs > 135 else "    ", say("modeguard: nobody"), say("endwalk: the end"), say(r"(?i)exception|access violation")))
print("%d starts, %d past 135 s" % (n, past))
