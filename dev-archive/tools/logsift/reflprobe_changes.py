# reflprobe_changes.py <log.txt> -- print only the moments the reflections probe (reflprobe:) or the place logger (place: James) changed state.
# Written 2026-12-18 /ms: the probe prints two long lines every 2 s; this sifts a 10-minute run to a screenful.
import re, sys
log = sys.argv[1]
last = {}
for ln in open(log, encoding='utf-8', errors='replace'):
    m = re.match(r'\[\d+-\d+-\d+ (\d+:\d+:\d+)', ln)
    if not m: continue
    t = m.group(1)
    if 'reflprobe: eye record' in ln:
        eye = 'R' if 'right of column' in ln else 'L'
        d = re.search(r'drawn now at (\S+ to \S+) in a (\d+ x \d+)', ln)
        s = re.search(r'stored rectangle (\S+ to \S+) \((AS DRAWN|NOT AS DRAWN)', ln)
        p = re.search(r'stored picture (\d+ x \d+)', ln)
        f = re.search(r'camera cut (\d), transforms reset (\d), read-only (\d), temporal (\d): history (USED|not used)', ln)
        ins = re.search(r'inside the stored bounds (\d+) %', ln)
        key = (d.groups() if d else None, s.groups() if s else None, p.group(1) if p else None, f.groups() if f else None, ins.group(1) if ins else None)
        k = 'probe' + eye
    elif 'place: James' in ln:
        r = re.search(r'reflections: (.*?); post', ln)
        key = (r.group(1) if r else None,)
        k = 'place'
    else:
        continue
    if last.get(k) != key:
        last[k] = key
        print(t, k, key)
