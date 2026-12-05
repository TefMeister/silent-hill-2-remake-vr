"""viewstate.py find | read <offset-hex> [<offset-hex> ...] | dump
   The two eyes' own scene records (FSceneViewState), read raw through the connector.
   Their addresses are the two references in the local player's ViewStates array (found each run: the array pointer sits
   at LocalPlayer + 0xD0 with count 2 in this build; each element is 0x38 bytes, the reference at +8).
   find : sets r.EyeAdaptation.PreExposureOverride to 4, then 16, and lists the float offsets that take those values in
          either record (the pre-exposure fields); puts the setting back.
   read : prints the floats at the given offsets in both records, five times a second apart.
   dump : every float that differs by more than 3 % between the two records (plausible values only), for a first look."""
import struct, sys, time, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03c-no-warp-72"))
import ue, sky
SIZE = 0x8000


def mem(addr, size):
    out = b""
    while len(out) < size:
        n = min(4096, size - len(out))
        d = ue.get("/api/explorer/memory?address=0x%X&size=%d" % (addr + len(out), n))["dump"]
        for line in d.splitlines():
            hx = line[18:18 + 50].split("|")[0].split()
            out += bytes(int(b, 16) for b in hx[:16])
    return out[:size]


def states():
    lp = int(ue.field(ue.get("/api/player")["controller"]["address"], "Player")["value"]["address"], 16)
    arr, num = struct.unpack_from("<Qi", mem(lp + 0xD0, 16))
    if num != 2: sys.exit("expected two view states, found %d" % num)
    el = mem(arr, 0x70)
    return struct.unpack_from("<Q", el, 8)[0], struct.unpack_from("<Q", el, 0x38 + 8)[0]


def floats(b):
    return struct.unpack("<%df" % (len(b) // 4), b)


L, R = states()
print("left eye's record 0x%X, right eye's 0x%X" % (L, R))
cmd = sys.argv[1] if len(sys.argv) > 1 else "dump"
if cmd == "find":
    hits = {}
    for v in (4.0, 16.0):
        sky.cmd("r.EyeAdaptation.PreExposureOverride %g" % v); time.sleep(2.0)
        for name, a in (("L", L), ("R", R)):
            f = floats(mem(a, SIZE))
            hits[(name, v)] = {i * 4 for i, x in enumerate(f) if abs(x - v) < 1e-4}
    sky.cmd("r.EyeAdaptation.PreExposureOverride 0")
    for name in "LR":
        both = sorted(hits[(name, 4.0)] & hits[(name, 16.0)])
        print(name, "floats that followed the setting:", " ".join("0x%X" % o for o in both))
elif cmd == "read":
    offs = [int(x, 16) for x in sys.argv[2:]]
    for k in range(5):
        fl, fr = mem(L, SIZE), mem(R, SIZE)
        print("  ".join("0x%X L %.5g R %.5g" % (o, struct.unpack_from("<f", fl, o)[0], struct.unpack_from("<f", fr, o)[0]) for o in offs), flush=True)
        time.sleep(1.0)
else:
    fl, fr = floats(mem(L, SIZE)), floats(mem(R, SIZE))
    n = 0
    for i, (a, b) in enumerate(zip(fl, fr)):
        if 1e-4 < abs(a) < 1e5 and 1e-4 < abs(b) < 1e5 and abs(a - b) > 0.03 * max(abs(a), abs(b)):
            print("0x%04X  L %12.5g  R %12.5g" % (i * 4, a, b)); n += 1
            if n > 150: break
