"""ptrs.py: the two eye records and the blocking-map pointer each holds (record + 0x25A0), plus the map's use count
(+8), frame number (+0x30) and update counter (+0x248)."""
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


lp = int(ue.field(ue.get("/api/player")["controller"]["address"], "Player")["value"]["address"], 16)
arr, num = struct.unpack_from("<Qi", mem(lp + 0xD0, 16))
print("view records:", num)
el = mem(arr, 0x38 * num)
for i in range(num):
    rec = struct.unpack_from("<Q", el, 0x38 * i + 8)[0]
    m = struct.unpack_from("<Q", mem(rec + 0x25A0, 8))[0]
    o = mem(m, 0x250)
    print("eye %d record 0x%X  map 0x%X  uses %d  frame %d  first %d  counter %d"
          % (i, rec, m, struct.unpack_from("<i", o, 8)[0], struct.unpack_from("<I", o, 0x30)[0], o[0x34],
             struct.unpack_from("<i", o, 0x248)[0]))
