"""abpoke.py <rva-hex>=<hexbytes> [more ...] [--rounds N] [--hold]: A/B/A frame time with code bytes changed in the
RUNNING game's memory only (nothing on disk; the old bytes go back after B, also when the reading fails).
--hold leaves the change in (for a picture or a thread sample) and prints how to put it back.
A test only, on the pretend headset, from a named throwaway save."""
import os, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-10d-less-to-draw"))
import measure, mem

def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    rounds = int(sys.argv[sys.argv.index("--rounds") + 1]) if "--rounds" in sys.argv else 1
    args = [a for a in args if "=" in a]
    g = mem.Game()
    pokes = [(int(a.split("=")[0], 16), bytes.fromhex(a.split("=")[1])) for a in args]
    olds = [g.read(r, len(d)) for r, d in pokes]
    def on():
        for r, d in pokes: g.poke(r, d)
    def off():
        for (r, d), o in zip(pokes, olds): g.poke(r, o)
    for (r, d), o in zip(pokes, olds): print("%08x: %s -> %s" % (r, o.hex(), d.hex()), flush=True)
    if "--hold" in sys.argv:
        on(); print("left in; put back with: mem.py poke " + " ; ".join("%x %s" % (r, o.hex()) for (r, d), o in zip(pokes, olds))); return
    try:
        a = measure.ms()
        for i in range(rounds):
            on()
            try: b = measure.ms()
            finally: off()
            a2 = measure.ms()
            print("round %d  A %.2f  B %.2f  A2 %.2f  saves %+.2f ms" % (i + 1, a, b, a2, (a + a2) / 2 - b), flush=True)
            a = a2
    except measure.Hurt as e:
        print("STOP: %s" % e, flush=True); sys.exit(2)

if __name__ == "__main__":
    main()
