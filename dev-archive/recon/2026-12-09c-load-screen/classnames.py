# classnames.py -- the game's own class and field names, read from the program file on disk (no game run).
# 2026-12-09 (/pd, SH2-035): how the load screen's class was found.
#   python -I classnames.py <SHProto-Win64-Shipping.exe> classes <regex>   native classes (stored UTF-16 as "USH...", "ASH...")
#   python -I classnames.py <exe> near <name> [span]                       the plain-text names stored around a field / function name
# Native class names sit in the program as UTF-16 with the C++ prefix (USHInGameMenuWidget = "Class /Script/SHProto.SHInGameMenuWidget").
# Field and function names sit as plain text, grouped by the class that owns them, so the names around one show its neighbours.
import re
import sys


def classes(d, pat):
    seen = {}
    for m in re.finditer(rb'(?:[A-Za-z0-9_]\x00){5,80}\x00\x00', d):
        t = m.group()[:-2].decode('utf-16le')
        if re.match(r'[UAF]SH', t) and re.search(pat, t):
            seen.setdefault(t, m.start())
    for t, a in sorted(seen.items()):
        print(hex(a), t, '->', 'Class /Script/SHProto.' + t[1:])


def near(d, word, span):
    for m in re.finditer(rb'(?<=\x00)' + re.escape(word.encode()) + rb'\x00', d):
        a = m.start()
        names = [x.decode() for x in re.findall(rb'[A-Za-z_][A-Za-z0-9_]{3,80}(?=\x00)', d[a - span:a + span])]
        print('==', word, hex(a))
        print(' '.join(names))
        print()


if __name__ == '__main__':
    data = open(sys.argv[1], 'rb').read()
    if sys.argv[2] == 'classes':
        classes(data, sys.argv[3])
    else:
        near(data, sys.argv[3], int(sys.argv[4]) if len(sys.argv) > 4 else 1500)
