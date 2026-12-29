"""radio.py [secs] [seconds of right stick first: James turned] : the radio cutscene played again by its own Activate (from first-encounter-autosave-a, the save right after it: once-only lifted in memory),
and round its end every ~0.06 s, when something changed: James's place and facing, his root part's facing, the control's, the view's holder, the enemy's bearing. SH2-197 / SH2-092"""
import json, math, sys, time, urllib.request, mq, trial as t
def yaw(a, n="K2_GetActorRotation"):
    r = mq.call(a, n); return None if not isinstance(r, dict) else r.get("yaw", r.get("y"))
def bearing(a, b): return math.degrees(math.atan2(b["y"] - a["y"], b["x"] - a["x"]))
def setf(a, name, v):
    r = urllib.request.Request(mq.B + "explorer/field", data=json.dumps({"address": a, "fieldName": name, "value": v}).encode(), headers={"Content-Type": "application/json"}); return urllib.request.urlopen(r, timeout=4).read()[:80]
def lua(code):
    r = urllib.request.Request(mq.B + "lua/exec", data=json.dumps({"code": code}).encode(), headers={"Content-Type": "application/json"}); return urllib.request.urlopen(r, timeout=6).read()[:160]
def player(level="MartinStreetEncounter_Cine"):
    return [a for c, f, a in mq.find("SHCutscenePlayer_0", 40) if c == "SHCutscenePlayer" and level in f][0]
def enemy(level="LyingFigure_SP"):
    for s in mq.of("/Script/Mai.MaiSpawner"):
        if level in s["fullName"]:
            f = mq.call(s["address"], "GetSpawnedActor")
            if isinstance(f, dict) and f.get("address"): return f["address"]
def say(m, words=("cutevent", "cutscreen", "cutfade", "says the player")):
    for l in t.since(m, "sh2vr]"):
        if any(w in l for w in words): print("   ", l[12:24], l[l.find("sh2vr]") + 7:][:230])
def watch(secs, stop_after=6.0):
    t0 = time.time(); last = None; over = None; seen = False; e = enemy()
    while time.time() - t0 < secs and (over is None or time.time() - over < stop_after):
        try:
            p = mq.get("player"); j = p["pawn"]["address"]; pc = p["controller"]["address"]; me = mq.loc(j); vt = mq.call(pc, "GetViewTarget"); vt = vt.get("className", "?") if isinstance(vt, dict) else str(vt)
            root = mq.call(j, "K2_GetRootComponent"); ry = yaw(root["address"], "K2_GetComponentRotation") if isinstance(root, dict) else None; el = mq.loc(e) if e else None
            row = (round(me["x"]), round(me["y"]), "James %.0f" % (yaw(j) or 0), "root %.0f" % (ry or 0), "control %.0f" % (yaw(pc, "GetControlRotation") or 0), vt[:18], el and "enemy at %.0f, %.0f cm" % (bearing(me, el), mq.dist(el, me)))
            cine = "Cine" in vt; seen = seen or cine
            if seen and not cine and over is None: over = time.time()
            if row != last and (not cine or last is None or last[5] != row[5]): print("%6.2f" % (time.time() - t0), time.strftime("%H:%M:%S.") + "%03d" % (time.time() % 1 * 1000), *row, flush=True)
            last = row
        except Exception as ex: print("%6.2f" % (time.time() - t0), "?", str(ex)[:70])
        time.sleep(0.03)
if __name__ == "__main__":
    secs = float(sys.argv[1]) if len(sys.argv) > 1 else 80
    a = player(); print("lifted:", setf(a, "bPlayOnlyOnce", False), setf(a, "bPlayedOnce", False)); j = mq.james()
    sp = mq.field(mq.field(a, "LevelSequenceActor")["address"], "SequencePlayer")["address"]; print("length", mq.call(sp, "GetDuration"), "frame rate", mq.call(sp, "GetFrameRate"))
    t.raw_head(0.0); t.james(-9230.0, 31040.0, 111.0); time.sleep(0.5)
    if len(sys.argv) > 2: import stick; stick.hold(float(sys.argv[2])); time.sleep(0.5)
    print("before: James", yaw(j)); m = t.mark(); print("Activate:", mq.call(a, "Activate")); watch(secs); say(m)
