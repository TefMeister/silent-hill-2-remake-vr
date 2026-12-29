"""makeghost.py : the empty body on demand: the spawner a save gave back (its figure class is the game's general default) is asked for a figure. [SH2-149 step 7]"""
import mq, reload as r
for s in r.spawners(): print("SpawnSingle:", mq.call(s, "SpawnSingle"))
r.show("made")
