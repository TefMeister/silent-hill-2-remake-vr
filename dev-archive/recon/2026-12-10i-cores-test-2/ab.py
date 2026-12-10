"""ab.py [rounds]: A/B/A of the render graph's worker way (0x3fea038: 45 33 c0 <-> 44 8b c0), memory only, and every
reading is thrown away and taken again when the game was paused, a menu was up or the pad box came (2026-12-10: the
timing tool's own Enter at the pad box opened the pause menu and five minutes of readings were of a paused game)."""
import os, sys, time, re
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-09f-first-person", "2026-12-10d-less-to-draw", "2026-12-10h-cores-test"): sys.path.insert(0, os.path.join(R, d))
import pressrun as p, unpause, measure as m, mem
RVA, NEW, OLD = 0x3fea038, bytes.fromhex("448bc0"), bytes.fromhex("4533c0")
g = mem.Game()
def clean():
    if unpause.paused():
        for a in unpause.menu(): p.ue.call(a, "ReturnToGame")
        time.sleep(2)
    return not unpause.paused() and not m.box_up()
def ms():
    for _ in range(4):
        ok0 = clean(); pos = p.log_len(); v = m.ms(); txt = p.log_from(pos)
        if ok0 and not unpause.paused() and "menu layer changed" not in txt and "dismissed" not in txt: return v
        print("  (a reading thrown away: paused or a box)", flush=True)
    sys.exit("cannot get a clean reading")
def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 3
    if g.read(RVA, 3) != OLD: g.poke(RVA, OLD); time.sleep(5)
    try:
        a = ms()
        for i in range(n):
            g.poke(RVA, NEW)
            try: b = ms()
            finally: g.poke(RVA, OLD)
            a2 = ms(); print("round %d  inline %.2f  worker %.2f  inline %.2f  saves %+.2f ms" % (i + 1, a, b, a2, (a + a2) / 2 - b), flush=True); a = a2
    except m.Hurt as e: print("STOP:", e); sys.exit(2)
if __name__ == "__main__": main()
