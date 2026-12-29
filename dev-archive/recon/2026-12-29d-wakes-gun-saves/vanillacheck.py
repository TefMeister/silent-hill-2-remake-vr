"""vanillacheck.py : in Vanilla, from mannequin-room-door: nothing of our list is there (no mannequin of ours, no gun, the med box where the game has it, no places lines in the log). [SH2-146, SH2-151, SH2-198]"""
import mq, trial as t, boxmoved as bm
print("med box:", {k: round(v) for k, v in mq.loc(bm.box()).items()}, "(the game's own: -10038 30717 93)")
def near(cls, x, y, r=60):
    out = []
    for c, f, a in mq.find(cls, 200):
        if c != cls or "Default__" in f: continue
        p = mq.loc(a)
        if p and ((p["x"] - x) ** 2 + (p["y"] - y) ** 2) ** 0.5 < r: out.append((f.split("PersistentLevel.")[-1], {k: round(v) for k, v in p.items()}))
    return out
print("mannequins at the desk:", near("Mannequin_CH_C", -10055, 30815)); print("pickups on the desk:", near("ItemBase_BP_C", -10045, 30700, 80))
L = [l for l in open(t.LOG, "rb").read().decode("utf-8", "replace").split("\n") if "sh2vr]" in l]
print("places lines in the log:", sum(" places:" in l for l in L), "| profile:", [l[l.find("sh2vr]") + 7:][:120] for l in L if "anilla" in l][:2])
