"""vbhitch.py <label> <secs> [passes] [run]: James walks (or runs, `run` = the left stick clicked in) down the street he
faces and back, through VR Bench's pretend stick, `passes` times; his place every 0.5 s to vbhitch-<label>.tsv.
The pretend headset's frame recorder runs beside it. A stutter on the first pass only = loading; on every pass = not.
[ID SH2-064] [ID SH2-015]"""
import os, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H); sys.path.insert(0, H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-09f-first-person", "2026-12-10d-less-to-draw"): sys.path.insert(0, os.path.join(R, d))
import pressrun as p, unpause, measure as m, vbwalk
ue = p.ue

def leg(tag, y, secs, run, rows):
    vbwalk.send(left=dict(stick=(0, y), stick_click=run)); t_end = time.time() + secs
    while time.time() < t_end:
        try: x, yy, z = ue.loc(ue.pawn())
        except Exception: x = yy = z = float("nan")
        rows.append((time.time(), tag, x, yy, z)); time.sleep(0.5)
    vbwalk.release()

if __name__ == "__main__":
    label, secs = sys.argv[1], float(sys.argv[2]); passes = int(sys.argv[3]) if len(sys.argv) > 3 else 2
    run = "run" in sys.argv[4:]; rows = []; pos0 = p.log_len()
    start = ue.loc(ue.pawn()); print("start", label, time.strftime("%H:%M:%S"), [round(v) for v in start], flush=True)
    for k in range(passes):
        leg("p%d-out" % (k + 1), 1, secs, run, rows); time.sleep(0.4)
        leg("p%d-back" % (k + 1), -1, secs, run, rows); time.sleep(0.4)
        print("  pass %d %s at %s paused %s" % (k + 1, time.strftime("%H:%M:%S"), [round(v) for v in ue.loc(ue.pawn())], unpause.paused()), flush=True)
    with open(os.path.join(H, "vbhitch-%s.tsv" % label), "w") as f:
        f.write("unix\tclock\tleg\tx\ty\tz\n")
        for t, n, x, y, z in rows: f.write("%.2f\t%s\t%s\t%.0f\t%.0f\t%.0f\n" % (t, time.strftime("%H:%M:%S", time.localtime(t)), n, x, y, z))
    far = max(((r[2] - start[0]) ** 2 + (r[3] - start[1]) ** 2) ** 0.5 for r in rows if r[2] == r[2])
    m.check(p.log_from(pos0))
    print("end", label, time.strftime("%H:%M:%S"), "furthest %.0f cm" % far, "stalls:",
          [l[12:24] + l.split("stall:")[1] for l in p.log_from(pos0).splitlines() if "stall:" in l] or "none", flush=True)
