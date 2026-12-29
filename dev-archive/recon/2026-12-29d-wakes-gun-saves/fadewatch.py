"""fadewatch.py [level word] [secs] : a cutscene played by its Activate, the camera manager's fade read as fast as the connector goes: colour, amount, on or off. Tells the game's own fade from ours
(ours carries the colour 1.1e-5 2.3e-5 3.7e-5, or the light one we go through). [SH2-092]"""
import struct, sys, time, mq, row, radio as r
w = sys.argv[1] if len(sys.argv) > 1 else "MartinStreetEncounter_Cine"; secs = float(sys.argv[2]) if len(sys.argv) > 2 else 4.0
a = [x for c, f, x in mq.find("CutscenePlayer_", 60) if c == "SHCutscenePlayer" and w in f and f.split("PersistentLevel.")[-1].count(".") == 0][0]
cm = int(mq.field(mq.get("player")["controller"]["address"], "PlayerCameraManager")["address"], 16)
def fade(): return struct.unpack("<5f", row.mem(cm + 0x2DC, 20)), struct.unpack("<I", row.mem(cm + 0x33F0, 4))[0] & 4
print("before", fade()); r.setf(a, "bPlayOnlyOnce", False); r.setf(a, "bPlayedOnce", False); print("Activate", mq.call(a, "Activate")); t0 = time.time(); last = None; n = 0
while time.time() - t0 < secs:
    v, on = fade(); n += 1; k = (tuple(round(x, 3) for x in v[:3]), round(v[4], 2), bool(on))
    if k != last: print("%5.2f colour %s amount %.2f %s" % (time.time() - t0, k[0], k[1], "on" if on else "off"))
    last = k
print(n, "looks")
