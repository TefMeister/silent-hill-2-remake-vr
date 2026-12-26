"""breakdown.py <out.tsv> "label: name=value name=value" ...     [ID SH2-163]  2026-12-26

What each part of the picture costs, standing still, while the game runs in VR on the real headset.
For each test, A/B/A: the frame as it is, the settings switched (through sh2vr_devcvars.txt, as cvar_ab.py does),
the frame with them, the old values back, the frame again.

Two numbers per reading, because the headset holds the game at its own pace (13.9 ms at 72 a second) and a saving that
reaches that pace is cut off in the frame time:
  frame ms   the plugin's heartbeat (what the player gets)
  engine card ms   the engine's own whole-frame card time (gputime.py; added 23:55, from the second place on)
  card ms    frame ms x the graphics card's load over the same seconds (nvidia-smi): the card's WORK per frame.
             When the frame sits at the headset's pace the card idles part of it, and this number still falls.
The saving of a part = card ms as it is (mean of A and A2) - card ms with the part off.
Stops with a loud line when James loses health or the controller-lost box is up. Reads and switches only; the dev
settings file is put back byte for byte at the end."""
import os, re, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__)); RECON = os.path.dirname(HERE); DEV = os.path.dirname(RECON)
sys.path.insert(0, os.path.join(DEV, "tools", "optimiser"))
for d in ("2026-12-10d-less-to-draw", "2026-12-03b-graded-bar"):
    sys.path.insert(0, os.path.join(RECON, d))
import cvar_ab as ab
import measure as m
import gputime

BASE = None   # the game's load address, asked once

SETTLE_S = 5
READ_S = 11          # two heartbeats of 5 s


def reading():
    """(frame ms, card load %) over the same seconds, after a settle"""
    time.sleep(SETTLE_S)
    mark = os.path.getsize(ab.LOG)
    smi = subprocess.Popen(["nvidia-smi", "--query-gpu=utilization.gpu", "--format=csv,noheader,nounits", "-lms", "500"],
                           stdout=subprocess.PIPE, text=True)
    global BASE
    eng = []
    t0 = time.time()
    while time.time() - t0 < READ_S:
        try:
            if BASE is None: BASE = gputime.base(gputime.pid())
            eng.append(gputime.sample(BASE)[0])
        except Exception:
            pass
        time.sleep(0.4)
    smi.terminate()
    loads = [float(x) for x in smi.stdout.read().split() if x.strip().replace(".", "").isdigit()]
    text = ab.log_from(mark)
    m.check(text)
    beats = [float(x) for x in re.findall(r"sh2vr\] alive: frame \d+, ([0-9.]+) ms avg, headset on", text)]
    if "headset off" in text: raise SystemExit("THE HEADSET IS ASLEEP: stopped")
    eng = sorted(eng)[len(eng) // 10: len(eng) - len(eng) // 10] or [float("nan")]   # the engine's own card time, the odd reading at each end dropped
    if not beats or not loads: return float("nan"), float("nan"), float("nan")
    return sum(beats) / len(beats), sum(loads) / len(loads), sum(eng) / len(eng)


def main():
    out = sys.argv[1]
    own = ab.own_lines()
    new = not os.path.exists(out)
    with open(out, "a", encoding="utf-8") as f:
        if new: f.write("time\tlabel\tsettings\twas\tA frame\tA load\tB frame\tB load\tA2 frame\tA2 load\tcard ms as it is\tcard ms with it\tsaving card ms\tsaving frame ms\tnote\tengine card ms as it is\tengine card ms with it\tsaving by the engine's own timer\n")
        try:
            for spec in sys.argv[2:]:
                if m.box_up(): raise SystemExit("THE CONTROLLER-LOST BOX IS UP: stopped")
                label, _, rest = spec.partition(":")
                settings = dict(p.split("=", 1) for p in rest.split())
                a, la, ea = reading()
                before, missing = ab.apply(own, settings)
                b, lb, eb = reading()
                ab.apply(own, before)
                a2, la2, ea2 = reading()
                base_f = (a + a2) / 2
                base_c = (a * la + a2 * la2) / 200
                with_c = b * lb / 100
                note = ("NOT IN THIS BUILD: " + " ".join(missing)) if missing else ""
                if len(before) < len(settings) - len(missing): note += " SOME NOT APPLIED"
                if abs(a - a2) > 0.4: note += " BASE MOVED %.2f" % (a2 - a)
                was = " ".join(f"{k}={v}" for k, v in before.items())
                f.write("\t".join([time.strftime("%H:%M:%S"), label.strip(), rest.strip(), was] +
                                  ["%.2f" % v for v in (a, la, b, lb, a2, la2, base_c, with_c, base_c - with_c, base_f - b)] + [note.strip()] +
                                  ["%.2f" % v for v in ((ea + ea2) / 2, eb, (ea + ea2) / 2 - eb)]) + "\n")
                f.flush()
                print(f"{label.strip():44s} frame {base_f:5.2f} -> {b:5.2f}   card {base_c:5.2f} -> {with_c:5.2f} ms   saves {base_c - with_c:+5.2f} card ms (engine timer {(ea + ea2) / 2:5.2f} -> {eb:5.2f}, {(ea + ea2) / 2 - eb:+5.2f})  {note}", flush=True)
        finally:
            ab.put_back(own)


if __name__ == "__main__":
    main()
