"""markerprobe.py : does the game's save keep a nameless pickup far under the world, on the same spot? Made through the connector, two ReloadGame round trips. [SH2-149 step 7]"""
import time, mq, trial as t, rounds as ro
Z = -50000.0; P = {"x": 100.0, "y": 0.0, "z": Z}
def under(): return [(i["address"], mq.loc(i["address"]), mq.field(i["address"], "bSaveGame")) for i in mq.of("/Script/SHProto.SHItemBase") if isinstance(mq.loc(i["address"]), dict) and mq.loc(i["address"])["z"] < -20000]
if __name__ == "__main__":
    print("before", under()); a = [i["address"] for i in mq.of("/Script/SHProto.SHItemBase", "ItemBase_BP_C")]; print(len(a), "pickups of that class in the world")
