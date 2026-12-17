"""traverse.py ADDR [side] [key] [secs]: put James in front of one of the game's traversal spots (a vault, a crawl, a
squeeze: an actor of class SHTraversalBase), facing it, press the interact key, and record what the game does with the
camera for SECS seconds, 10 times a second: is a traversal playing, who holds the view, the game's cutscene flag, where
James is, is the game paused. Pictures of the pretend headset at 0.7, 1.5 and 2.5 s (tr-<name>-N.png). Then the
plugin's firstperson: / cutscreen: lines written meanwhile, and the state 3 s after the end.
side: f, b, r, l = which side of the spot James starts on (its forward, back, right, left), 90 cm out.  [SH2-008]"""
import json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen"))
import pressrun as p
import unpause
ue = p.ue
OUT_CM = float(os.environ.get("OUT_CM", "60"))
CAPSULE_HALF = 92.0


def vec(addr, fn):
    r = ue.call(addr, fn).get("result") or {}
    return (r.get("x", 0.0), r.get("y", 0.0), r.get("z", 0.0))


def obj_name(r):
    if isinstance(r, dict): r = r.get("fullName") or r.get("name") or r.get("address") or r
    return str(r).split(".")[-1][:60]


def traversal_comp(pawn):
    pn = str(ue.get("/api/explorer/object?address=%s" % pawn).get("fullName", "")).split(".")[-1]
    for o in ue.get("/api/explorer/objects_by_class?className=/Script/SHProto.SHCharacterPlayTraversalComponent&limit=20")["results"]:
        if pn and pn in o.get("fullName", ""): return o["address"]
    return None


def playing(tc):
    try:
        f = ue.field(tc, "CurrentlyPlayingTraversal")
        v = f.get("value", f)
        if isinstance(v, dict): return obj_name(v) if v.get("address") not in (None, "0x0", "0x0000000000000000") else ""
        return "" if v in (None, "", "null", "0x0") else str(v)
    except Exception as e: return "?" + str(e)[:30]


def ensure_play():
    if unpause.paused():
        for a in unpause.menu(): ue.call(a, "ReturnToGame")
        time.sleep(0.6)
        if unpause.paused():
            ue.call(unpause.gs, "SetGamePaused", {"WorldContextObject": ue.pawn(), "bPaused": False}); time.sleep(0.4)
        return "was paused; now paused: %s" % unpause.paused()
    return "not paused"


def main(addr, side, key, secs):
    pawn = ue.pawn()
    pc = ue.get("/api/player").get("controller", {}).get("address")
    st = ue.get("/api/explorer/search?query=Default__SHCharacterStatics&limit=1")["results"][0]["address"]
    tc = traversal_comp(pawn)
    o = ue.loc(addr)
    try:   # the spot's own icon marks the plane James crosses; the actor's root can sit 70 cm behind it
        ic = ue.field(addr, "TraversalIcon").get("value")
        il = ue.call(ic["address"], "K2_GetComponentLocation").get("result")
        o = (il["x"], il["y"], o[2])
    except Exception: pass
    fwd = vec(addr, "GetActorForwardVector"); right = vec(addr, "GetActorRightVector")
    d = {"f": fwd, "b": tuple(-v for v in fwd), "r": right, "l": tuple(-v for v in right)}[side]
    start = (o[0] + d[0] * OUT_CM, o[1] + d[1] * OUT_CM, o[2] + CAPSULE_HALF)
    yaw = math.degrees(math.atan2(-d[1], -d[0]))
    name = obj_name(ue.get("/api/explorer/object?address=%s" % addr).get("fullName", addr))
    print("spot %s at %s; James to %s, facing yaw %.0f; traversal part %s" % (name, [round(v) for v in o], [round(v) for v in start], yaw, tc))
    print(ensure_play())
    ue.setloc(pawn, *start)
    rot = {"Pitch": 0.0, "Yaw": yaw, "Roll": 0.0}
    ue.call(pawn, "K2_SetActorRotation", {"NewRotation": rot, "bTeleportPhysics": True})
    if pc: ue.call(pc, "SetControlRotation", {"NewRotation": rot})
    time.sleep(1.2)
    print("settled at", [round(v) for v in ue.loc(pawn)], ensure_play())
    pos = p.log_len()
    t0 = time.time(); shots = [0.7, 1.5, 2.5]; rows = []; last = None
    if key == "pad": print("pad A:", ue.post("/api/input/gamepad", {"buttons": {"a": True}, "duration": 0.3}).get("buttons"))
    elif key == "vb":   # 2026-12-17: the connector's pad does not reach the game in VR; the pretend controller's A through VR Bench
        sys.path.insert(0, os.path.join(HERE, "..", "2026-12-17-loading-hitch")); import vbwalk; vbwalk.send(right=dict(a=True)); time.sleep(0.3); vbwalk.release(); print("VR Bench A pressed")
    elif key != "none": ue.post("/api/input/key", {"key": key, "eventType": "tap"})
    while time.time() - t0 < secs:
        t = time.time() - t0
        vt = obj_name(ue.call(pc, "GetViewTarget").get("result")) if pc else "?"
        row = (playing(tc), vt, ue.call(st, "IsCharacterInCutscene", {"Character": pawn}).get("result"), unpause.paused())
        if row != last:
            print("%5.1f s  traversal: %-34s view: %-40s cutscene flag: %s  paused: %s  James %s" % (t, row[0] or "-", row[1], row[2], row[3], [round(v) for v in ue.loc(pawn)]), flush=True)
            last = row
        rows.append(row)
        if shots and t >= shots[0]:
            p.vb_sim.screenshot(os.path.join(HERE, "tr-%s-%s-%d.png" % (name, side, 4 - len(shots)))); shots.pop(0)
        time.sleep(0.1)
    time.sleep(3.0)
    print("3 s after: traversal %s; view %s; paused %s; James %s" % (playing(tc) or "-", obj_name(ue.call(pc, "GetViewTarget").get("result")), unpause.paused(), [round(v) for v in ue.loc(pawn)]))
    for l in p.log_from(pos).splitlines():
        if "firstperson:" in l or "cutscreen:" in l or "roomscale:" in l: print("  LOG " + l[26:330].rstrip())
    return any(r[0] for r in rows)


if __name__ == "__main__":
    a = sys.argv[1:]
    main(a[0], a[1] if len(a) > 1 else "f", a[2] if len(a) > 2 else "e", float(a[3]) if len(a) > 3 else 8.0)
