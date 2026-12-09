"""ptrs_lib.pair(): one short line: the two eye records' map pointers and the shared map's use count."""
import os, struct, sys
R = os.path.join(os.path.expanduser("~"), "github-backups", "silent-hill-2-remake-vr", "dev-archive", "recon")
sys.path.insert(0, os.path.join(R, "2026-12-03b-graded-bar"))
import ue


def mem(addr, size):
    out = b""
    while len(out) < size:
        n = min(4096, size - len(out))
        d = ue.get("/api/explorer/memory?address=0x%X&size=%d" % (addr + len(out), n))["dump"]
        for line in d.splitlines():
            hx = line[18:18 + 50].split("|")[0].split()
            out += bytes(int(b, 16) for b in hx[:16])
    return out[:size]


def pair():
    lp = int(ue.field(ue.get("/api/player")["controller"]["address"], "Player")["value"]["address"], 16)
    arr, num = struct.unpack_from("<Qi", mem(lp + 0xD0, 16))
    el = mem(arr, 0x38 * num)
    maps = []
    for i in range(num):
        rec = struct.unpack_from("<Q", el, 0x38 * i + 8)[0]
        m = struct.unpack_from("<Q", mem(rec + 0x25A0, 8))[0]
        maps.append((m, struct.unpack_from("<i", mem(m + 8, 4))[0]))
    same = num == 2 and maps[0][0] == maps[1][0]
    return "%d records, %s, uses %s" % (num, "ONE map" if same else "own maps", "/".join(str(u) for _, u in maps))
