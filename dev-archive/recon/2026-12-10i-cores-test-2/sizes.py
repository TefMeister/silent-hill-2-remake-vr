"""sizes.py: is the card the limit once the worker way is on? Frame time at inner size 58 and 40 %, each way
(ab.py's clean readings: none taken paused). Ends on 58 % and the game's own bytes."""
import ab
m, g = ab.m, ab.g
try:
    for way, b in (("worker", ab.NEW), ("inline", ab.OLD), ("worker", ab.NEW), ("inline", ab.OLD)):
        g.poke(ab.RVA, b)
        for sp in (58, 40):
            m.sky.cmd("r.ScreenPercentage %d" % sp); print("%s  %d %%: %.2f ms" % (way, sp, ab.ms()), flush=True)
finally:
    g.poke(ab.RVA, ab.OLD); m.sky.cmd("r.ScreenPercentage 58")
