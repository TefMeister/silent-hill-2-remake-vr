"""freshlook.py : after a fresh start: what of ours, or of the general enemy class, is in the world? [SH2-149 step 7]"""
import mq, reload as r, markerprobe as mp, nameless_find as nf
print("our spawners:", r.spawners(), "| marks:", [m[1] for m in mp.under()], "| pickups at the desk:", [nf.row(a) for a in nf.near()])
for w in ("Monster_CH_C", "Mannequin_CH_C", "Monster_SP_C"):
    print(w, [(n.split(".")[-1], {k: round(v) for k, v in mq.loc(a).items()}) for c, n, a in mq.find(w, 60) if c == w and "Default__" not in n and "PersistentLevel" in n and isinstance(mq.loc(a), dict)])
