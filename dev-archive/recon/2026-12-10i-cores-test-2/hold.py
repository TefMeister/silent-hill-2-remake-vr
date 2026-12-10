"""hold.py: the render graph's priority bytes in (0x3fea038: 45 33 c0 -> 44 8b c0), held; a picture before, then
30 s watched (process up, the plugin's alive line still coming, health), a picture after. Leaves the change IN."""
import os, sys, time, re
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-10d-less-to-draw", "2026-12-10h-cores-test"): sys.path.insert(0, os.path.join(R, d))
import pressrun as p, measure as m, mem
RVA, NEW, OLD = 0x3fea038, bytes.fromhex("448bc0"), bytes.fromhex("4533c0")
g = mem.Game(); print("around: %s" % g.read(0x3fea025, 0x23).hex(), flush=True)
was = g.read(RVA, 3)
if was != OLD: sys.exit("unexpected bytes %s" % was.hex())
p.vb_sim.screenshot(os.path.join(H, "armory-inline-1.png")); time.sleep(2); p.vb_sim.screenshot(os.path.join(H, "armory-inline-2.png"))
pos = p.log_len(); g.poke(RVA, NEW); t = time.time(); print("in at %s: %s" % (time.strftime("%H:%M:%S"), g.read(RVA, 3).hex()), flush=True)
for i in range(6):
    time.sleep(5)
    up = p.running(p.EXE); txt = p.log_from(pos)
    al = re.findall(r"alive: frame (\d+), ([\d.]+) ms", txt); bad = [l[:200] for l in txt.splitlines() if "dereference" in l or "Exception" in l or "watch: health" in l]
    print("%2d s: game up %s, alive lines %s, %s" % (time.time() - t, up, al[-1:] , bad[-2:]), flush=True)
    if not up: sys.exit("THE GAME IS GONE")
p.vb_sim.screenshot(os.path.join(H, "armory-worker-1.png")); time.sleep(2); p.vb_sim.screenshot(os.path.join(H, "armory-worker-2.png"))
print("held; put back with: mem.py poke 3fea038 4533c0")
