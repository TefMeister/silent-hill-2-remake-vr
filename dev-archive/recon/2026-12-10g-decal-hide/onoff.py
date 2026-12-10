"""onoff.py [file text when on]: the draws a frame (per stage) with the decal hide module counting only, then on, then counting only again.
Exact counts from cmdcount (needs sh2vr_cmdcount.txt); stops when James is hurt or the controller box is up."""
import os, re, sys, time, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-10d-less-to-draw")); sys.path.insert(0, os.path.join(H, "..", "2026-12-03b-graded-bar"))
import measure as m, ue
F = os.path.join(m.PROFILE, "sh2vr_decalhide.txt")
def box_up():
    try:
        for o in ue.get("/api/explorer/objects_by_class?className=/Script/GameBase.LostPadWidget&limit=10")["results"]:
            if "Default__" not in o["fullName"] and ue.call(o["address"], "IsVisible").get("result"): return True
    except Exception: pass
    return False
def read(wait, take=3.2):
    time.sleep(wait); pos = os.path.getsize(m.LOG); time.sleep(take)
    text = m.read_from(pos); m.check(text)
    if box_up(): raise m.Hurt("THE CONTROLLER-DISCONNECTED BOX IS UP")
    d = [float(x) for x in re.findall(r"cmdcount: per frame.*? draws ([\d.]+)", text)]
    pc = [float(x) for x in re.findall(r"cmdcount: per frame.*?pipeline changes ([\d.]+)", text)]
    st = collections.Counter(); lines = re.findall(r"cmdcount: stages \(.*?\): (.*)", text)
    for line in lines:
        for w, h, x, t, dr, i in re.findall(r"(\d+)x(\d+)@(\d+),(\d+\+?d?): (\d+)/(\d+)", line):
            if 700 <= int(w) < 1000: st[t] += int(dr) / len(lines)
    out = re.findall(r"decalhide: .*?(OUT now|would be out) (\d+)", text)
    late = re.findall(r"LATE its own surface was already drawn (\d+)", text)
    return sum(d) / max(1, len(d)), sum(pc) / max(1, len(pc)), {k: round(v) for k, v in sorted(st.items())}, out[-1] if out else None, sum(int(x) for x in late)
on = sys.argv[1] if len(sys.argv) > 1 else "1"
old = open(F).read() if os.path.exists(F) else None
try:
    for tag, text, wait in [("count only", "0", 8.0), ("ON  " + on, on, 12.0), ("count only", "0", 8.0)]:
        open(F, "w").write(text + "\n")
        d, pc, st, out, late = read(wait)
        print("%-22s draws %6.0f  pipeline changes %5.0f  %s  %s" % (tag, d, pc, st, out), flush=True)
except m.Hurt as e: print("STOP:", e)
finally:
    if old is not None: open(F, "w").write(old)
