"""Print the identifier strings that sit near each occurrence of a word in the exe (reflection names cluster by class)."""
import re, sys
data = open(sys.argv[1], 'rb').read()
word = sys.argv[2].encode()
span = int(sys.argv[3]) if len(sys.argv) > 3 else 1500
idre = re.compile(rb'[A-Za-z_][A-Za-z0-9_ ]{2,90}\x00')
last = -10**9
for m in re.finditer(re.escape(word), data):
    if m.start() - last < span: continue
    last = m.start()
    lo, hi = max(0, m.start() - span), m.start() + span
    out = [s.group()[:-1].decode() for s in idre.finditer(data, lo, hi)]
    print(f"== 0x{m.start():X}: " + " | ".join(out))
