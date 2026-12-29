"""offermap.py : from mannequin-room-door, the mannequin off the list, nothing pressed: from places round the desk, James looks at the gun, then at the med box: which of the two does the game offer (icon state 2)? [SH2-198]"""
import os, time, mq, trial as t, aimmap as am, radio as r, boxmoved as bm
if __name__ == "__main__":
    own = os.path.join(t.P, "sh2vr_places.txt")
    try:
        open(own, "w").write("\n".join(l for l in open(t.SHIPPED).read().splitlines() if not l.startswith("id=PL-001")) + "\n"); time.sleep(2.5); t.raw_head(0.0); time.sleep(0.4); t.HEADING["yaw"] = r.yaw(mq.james())
        b = bm.box(); print("box", {k: round(v) for k, v in mq.loc(b).items()}); print("James at        look at gun: gun/box   look at box: gun/box")
        for x, y in ((-9990, 30640), (-9990, 30670), (-9990, 30690), (-9990, 30705), (-9990, 30715), (-9990, 30735), (-9990, 30755), (-9965, 30660), (-9965, 30700), (-9965, 30740), (-9940, 30700)):
            t.james(float(x), float(y)); time.sleep(0.6); g = am.near(); out = []
            for tx, ty, tz in ((-10045, 30692, 92), (-10048, 30750, 95)):
                am.aim(tx, ty, tz); time.sleep(0.45); out.append("%s/%s" % (bm.state(g["Pistol"][0]) if "Pistol" in g else "far", bm.state(b)))
            print("%d %d   %12s %20s" % (x, y, *out), flush=True)
    finally:
        if os.path.exists(own): os.remove(own)
