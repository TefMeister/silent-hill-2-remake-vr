"""takecheck.py [try] : why is a thing not taken? The hover ray's own start and direction (James's RaycastDetector, +0x318 / +0x330, by the reader 2026-12-29), what blocks a take, and each near pickup's state
(0 hidden, 1 near but not looked at, 2 looked at, 3 used). `try` = the game's own take of the nearest one, without a button. [SH2-151]"""
import struct, sys, mq, row
j = mq.james(); at = mq.loc(j); d = mq.field(j, "RaycastDetector")["address"]
v = struct.unpack("<6d", row.mem(int(d, 16) + 0x318, 48)); print("James", at, "\nray from %.1f %.1f %.1f towards %.3f %.3f %.3f" % v)
print("interact blocked", mq.call(d, "IsInteractBlocked"), "| hover blocked", mq.call(d, "IsHoverBlocked"))
slot = mq.field(j, "GenericSlot"); bag = mq.field(j, "Items")["address"]
print("slot busy with", mq.field(slot["address"], "ActiveInteraction") if isinstance(slot, dict) else slot, "| item screen", mq.field(bag, "ItemExecutive"))
near = []
for i in mq.of("/Script/SHProto.SHItemBase"):
    p = mq.loc(i["address"])
    if isinstance(p, dict) and mq.dist(p, at) < 400: near.append((mq.dist(p, at), i["address"], p))
for cm, a, p in sorted(near):
    ic = mq.field(a, "InteractionIcon"); de = mq.field(a, "InteractionDetectable"); w = [p[k] - v[n] for n, k in enumerate("xyz")]; t = sum(w[n] * v[3 + n] for n in range(3))
    off = sum((w[n] - t * v[3 + n]) ** 2 for n in range(3)) ** 0.5
    print("%4.0f cm" % cm, (mq.field(a, "ItemData") or {}).get("RowName"), "state", (mq.field(ic["address"], "State") or {}).get("value"), "| the ray passes %.0f cm from it, %.0f cm along" % (off, t), "| can be taken from here:", mq.call(de["address"], "CanBeDetectedByActorOnChannel", {"Detector": j, "CollisionChannel": 15, "Distance": cm}))
if "try" in sys.argv and near:
    a = sorted(near)[0][1]; g = mq.field(a, "InteractionGeneric")["address"]
    print("TryStartInteraction:", mq.call(g, "TryStartInteraction", {"Slot": slot["address"]}))
