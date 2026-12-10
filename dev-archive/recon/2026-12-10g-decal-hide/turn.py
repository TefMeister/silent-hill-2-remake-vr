"""turn.py [amp deg] [hz] [seconds]: the pretend head sweeps left and right while the decal hide module is ON; prints
what the module logged: decals taken out, put back, and how many came back LATE (after their own surface was on
screen). A pure head turn must give 0 late: a decal is only ever out while its whole box is in the middle of the view."""
import os, re, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-10d-less-to-draw")); sys.path.insert(0, os.path.join(H, "..", "2026-12-09d-b065-load-screen"))
import measure as m, pressrun as p
amp = float(sys.argv[1]) if len(sys.argv) > 1 else 60.0; hz = float(sys.argv[2]) if len(sys.argv) > 2 else 0.5; secs = float(sys.argv[3]) if len(sys.argv) > 3 else 20.0
F = os.path.join(m.PROFILE, "sh2vr_decalhide.txt"); old = open(F).read() if os.path.exists(F) else None
open(F, "w").write("1\n"); time.sleep(8.0); m.clear_box()
pos = os.path.getsize(m.LOG)
p.vb_sim.sweep(True, amp, hz); time.sleep(secs); p.vb_sim.sweep(False); time.sleep(3.0)
text = m.read_from(pos); m.check(text)
tot = {"taken out": 0, "put back": 0, "left": 0, "neighbour": 0, "LATE": 0, "other": 0}; outs = []
for o, a, b, c, d, e, f in re.findall(r"OUT now (\d+) \| since the last line: taken out (\d+), put back (\d+) \(left the middle of the view or came near (\d+), a neighbour was drawn first (\d+), LATE its own surface was already drawn (\d+), other (\d+)\)", text):
    outs.append(int(o)); tot["taken out"] += int(a); tot["put back"] += int(b); tot["left"] += int(c); tot["neighbour"] += int(d); tot["LATE"] += int(e); tot["other"] += int(f)
print("head sweep +-%.0f degrees at %.2f Hz for %.0f s (top speed %.0f degrees a second): out at each second %s" % (amp, hz, secs, amp * 6.2832 * hz, outs))
print(tot)
if old is None: os.remove(F)
else: open(F, "w").write(old)
