"""row.py <row> ... : the item table's row read straight from memory: which model it names (its Mesh field, a soft path: two names). [SH2-151]"""
import re, struct, sys, mq
def mem(a, n):
    out = b""
    while n > 0:
        k = min(n, 4096); t = mq.get("explorer/memory", address=hex(a), size=k)["dump"]; b = b""
        for line in t.splitlines(): b += bytes.fromhex("".join(re.findall(r"\b[0-9A-F]{2}\b", line[16:].split("|")[0])))
        out += b[:k]; a += k; n -= k
    return out
def table(): return int([a for c, f, a in mq.find("Items_DT.Items_DT", 5) if c == "DataTable"][0], 16)
if __name__ == "__main__":
    data, num = struct.unpack("<Qi", mem(table() + 0x30, 12)); rows = {}
    raw = mem(data, num * 24)
    for i in range(num):
        idx, no, ptr = struct.unpack_from("<iiQ", raw, i * 24)
        if ptr: rows[(idx, no)] = ptr
    print(len(rows), "rows")
    # the row of a loaded pickup gives name number -> address; the handgun's comes from our own pickup's ItemData
    for x in mq.of("/Script/SHProto.SHItemBase"):
        a = int(x["address"], 16); off = [f for f in mq.get("explorer/type", typeName="BlueprintGeneratedClass /Game/Game/Gameplay/Interactions/Items/ItemBase_BP.ItemBase_BP_C")["fields"] if f["name"] == "ItemData"][0]["offset"]
        key = struct.unpack("<ii", mem(a + int(str(off), 0) + 8, 8)); d = mq.field(x["address"], "ItemData")
        print(x["fullName"][-32:], (d or {}).get("RowName"), key, hex(rows.get(key, 0)))
        if key in rows: print("   ", mem(rows[key], 0x60).hex(" ", 8))
        m = mq.field(x["address"], "Mesh"); print("    model:", (mq.field(m["address"], "StaticMesh") or {}).get("fullName") if isinstance(m, dict) else m, "| at", mq.loc(x["address"]))
