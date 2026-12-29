"""nameless_find.py : the pickups within 1.5 m of the desk and their rows (for nosave.py). [SH2-151]"""
import mq
D = {"x": -10045, "y": 30690, "z": 92}
def near(): return [i["address"] for i in mq.of("/Script/SHProto.SHItemBase") if isinstance(mq.loc(i["address"]), dict) and mq.dist(mq.loc(i["address"]), D) < 150]
def row(a): return (mq.field(a, "ItemData") or {}).get("RowName") if isinstance(mq.field(a, "ItemData"), dict) else None
