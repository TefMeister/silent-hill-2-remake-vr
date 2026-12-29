"""trial.py : helpers for one-word-at-a-time tests of a placed enemy on the pretend headset (SH2-149 steps 4 to 7). 2026-12-29
   lists(wake)        the profile's own list with PL-001 on this wake word (None = the shipped list again)
   cmd(text)          one dev command into sh2vr_placecmd.txt (here | hand | status | reset | wake | hit)
   head(yaw, pitch)   the pretend head, in the GAME's degrees (90 = the game's +Y); james(x, y) puts James (z 111)
   since(mark)        the mod's `places` lines since a mark (mark = size of the log)
   wait(word, secs)   until a places line holds the word"""
import json, math, os, re, time, mq
P = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping"); LOG = os.path.join(P, "log.txt")
POSE = os.path.expandvars(r"%LOCALAPPDATA%\OpenXR-Simulator\head_pose_command.json")
SHIPPED = os.path.join(P, "data", "sh2vr_places.txt")
HEADING = {"yaw": 0.0}     # the pretend room's zero in the game's degrees (James faced this way at the start); found by calibrate()
def mark(): return os.path.getsize(LOG)
def since(m, word="places:"):
    with open(LOG, "rb") as f: f.seek(m); t = f.read().decode("utf-8", "replace")
    return [re.sub(r"^\[[\d-]+ ([\d:.]+)\].*?\[sh2vr\] ", r"\1 ", l)[:400] for l in t.splitlines() if word in l]
def wait(word, secs, m, more="places:"):
    end = time.time() + secs
    while time.time() < end:
        for l in since(m, more):
            if word in l: return l
        time.sleep(0.1)
    return None
def cmd(t):
    m = mark(); open(os.path.join(P, "sh2vr_placecmd.txt"), "w").write(t + "\n"); time.sleep(1.4); return since(m)
def lists(wake=None, enemy=True, gun=True):
    own = os.path.join(P, "sh2vr_places.txt"); m = mark()
    if wake is None and enemy and gun:
        if os.path.exists(own): os.remove(own)
    else:
        out = []
        for l in open(SHIPPED, encoding="utf-8"):
            if l.startswith("id=PL-001"):
                if not enemy: continue
                if wake is not None: l = re.sub(r"wake=\S+ ", ("wake=%s " % wake) if wake else "", l)
            if l.startswith("id=PL-002") and not gun: continue
            out.append(l)
        open(own, "w", encoding="utf-8").write("".join(out))
    return wait("the list read AGAIN", 4, m)
def raw_head(yaw, pitch=0.0): json.dump({"x": 0.0, "y": 1.7, "z": 0.0, "yaw": math.radians(yaw), "pitch": math.radians(pitch)}, open(POSE, "w"))
def head(yaw, pitch=0.0): raw_head(-(yaw - HEADING["yaw"]), pitch)
def look_at(x, y, z, fr=None):
    j = fr or mq.loc(mq.james()); dx, dy = x - j["x"], y - j["y"]; e = 165.0 + 14.0
    head(math.degrees(math.atan2(dy, dx)), math.degrees(math.atan2(z - e, math.hypot(dx, dy))))
def james(x, y, z=111.0): return mq.call(mq.james(), "K2_SetActorLocation", {"NewLocation": {"x": x, "y": y, "z": z}, "bSweep": False, "bTeleport": True})
def fresh(wake, x=-9965.0, y=30240.0):
    """James back at the door, looking away; the list on this word; everything placed anew; waits until it sleeps"""
    head(-90.0); james(x, y); time.sleep(0.3)
    lists(wake); m = mark(); cmd("reset"); l = wait("PL-001 MADE", 12, m); time.sleep(1.3); return l
