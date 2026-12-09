"""watch.py [SECS]: hands off. While someone plays, one line whenever any of these changes: the traversal James is in
(and its kind: 1 crawl, 2 squeeze, 3 vault, 4 climb), who holds the view, the game's cutscene flag, paused; and every
new firstperson: / cutscreen: line of the plugin's log. Sends no key, moves nothing, never unpauses. A picture of the
pretend headset 0.5 s into every traversal and every view change (w-<n>.png).  [SH2-008]"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen"))
import pressrun as p
import unpause
ue = p.ue
KIND = {1: "crawl", 2: "squeeze", 3: "vault", 4: "climb"}

def short(r):
    if isinstance(r, dict): r = r.get("fullName") or r.get("address") or r
    return str(r).split(".")[-1][:48]

def tcomp(pawn):
    pn = short(ue.get("/api/explorer/object?address=%s" % pawn).get("fullName", ""))
    for o in ue.get("/api/explorer/objects_by_class?className=/Script/SHProto.SHCharacterPlayTraversalComponent&limit=20")["results"]:
        if pn and pn in o.get("fullName", ""): return o["address"]

def trav(tc):
    v = ue.field(tc, "CurrentlyPlayingTraversal").get("value")
    if not isinstance(v, dict) or not v.get("address"): return "-"
    try: k = ue.field(v["address"], "Type").get("value", {}).get("value")
    except Exception: k = None
    return "%s (%s)" % (KIND.get(k, k), short(ue.call(v["address"], "GetOwner").get("result")))

secs = float(sys.argv[1]) if len(sys.argv) > 1 else 1500
t0 = time.time(); pos = p.log_len(); last = None; pawn = None; n = 0; shot_at = None
st = ue.get("/api/explorer/search?query=Default__SHCharacterStatics&limit=1")["results"][0]["address"]
trace = []; trace_left = 0; turn_until = 0; turn = []; turn_c = []
print("watching, hands off", flush=True)
while time.time() - t0 < secs:
    try:
        pw = ue.pawn()
        if pw != pawn: pawn = pw; tc = tcomp(pw); pc = ue.get("/api/player")["controller"]["address"]; cm = ue.field(pc, "PlayerCameraManager").get("value")["address"]
        row = (trav(tc), short(ue.call(pc, "GetViewTarget").get("result")), ue.call(st, "IsCharacterInCutscene", {"Character": pw}).get("result"), unpause.paused())
        if row[0] != "-" or trace_left > 0:   # the camera against James through a move, and 1.5 s after: trace.tsv
            trace_left = 10 if row[0] != "-" else trace_left - 1
            cl = ue.call(cm, "GetCameraLocation").get("result") or {}; jl = ue.loc(pw)
            cr = ue.call(cm, "GetCameraRotation").get("result") or {}; ar = ue.call(pw, "K2_GetActorRotation").get("result") or {}
            off = (cl.get("x", 0) - jl[0], cl.get("y", 0) - jl[1], cl.get("z", 0) - jl[2])
            trace.append((time.time(), row[0], row[1], off, cr.get("y"), ar.get("y"), jl))
        elif trace:
            import math
            d = [math.hypot(t[3][0], t[3][1]) for t in trace]
            with open(os.path.join(HERE, "trace.tsv"), "a") as f:
                for t in trace: f.write("%.2f\t%s\t%s\t%.0f\t%.0f\t%.0f\t%s\t%s\t%s\n" % (t[0] - trace[0][0], t[1], t[2], t[3][0], t[3][1], t[3][2], t[4], t[5], [round(v) for v in t[6]]))
                f.write("\n")
            print("   TRACE %d samples: the camera's distance sideways from James: at the start %.0f cm, the most %.0f cm (at %.1f s), at the end %.0f cm; its height above him %.0f to %.0f cm" % (len(trace), d[0], max(d), trace[d.index(max(d))][0] - trace[0][0], d[-1], min(t[3][2] for t in trace), max(t[3][2] for t in trace)), flush=True)
            trace = []
        if row != last:
            if last is None or row[:3] != last[:3] or row[3] != last[3]:
                print("%s  traversal: %s | view: %s | cutscene flag: %s | paused: %s | James %s" % ((time.strftime("%H:%M:%S"),) + row + ([round(v) for v in ue.loc(pw)],)), flush=True)
            if last is not None and (row[0] != last[0] and row[0] != "-" or row[1] != last[1]): shot_at = time.time() + 0.5
            last = row
        if shot_at and time.time() >= shot_at:
            n += 1; p.vb_sim.screenshot(os.path.join(HERE, "w-%d.png" % n)); print("   picture w-%d.png" % n, flush=True); shot_at = None
    except Exception as e:
        if not p.running(p.EXE): print("game gone", flush=True); break
    new = p.log_from(pos); pos += len(new.encode("utf-8", "replace"))
    for l in new.splitlines():
        if "firstperson:" in l or "cutscreen:" in l or "traversalview:" in l: print("   LOG " + l[26:300].rstrip(), flush=True)
        if "seen and let through" in l: turn_until = time.time() + 6.0; turn = []
    if turn_until:   # after a look-turn: the camera's own direction and the game's control direction for 6 s
        try:
            turn.append((ue.call(cm, "GetCameraRotation").get("result") or {}).get("y", 0.0)); turn_c.append((ue.call(pc, "GetControlRotation").get("result") or {}).get("y", 0.0))
        except Exception: pass
        if time.time() > turn_until and turn:
            w = lambda d: (d + 180.0) % 360.0 - 180.0
            print("   TURN in the 6 s after it: the camera's direction went from %.0f to %.0f degrees (the furthest from the start: %.0f); the control direction from %.0f to %.0f" % (turn[0], turn[-1], max(abs(w(v - turn[0])) for v in turn), turn_c[0], turn_c[-1]), flush=True)
            turn_until = 0; turn = []; turn_c = []
    time.sleep(0.15 if not trace else 0.0)
