r"""greystart.py <label> <player name> ... : scenes of Lv_EastCity_06_Logic (James taken there first) played by their own Activate and filmed: does the start go black, then into the game's own light, then the picture?
Sheet of every third frame, 0.1 s before the scene to 5 s after its start; the mod's own cutfade / cutscreen lines. Each scene stopped after 6.5 s. [SH2-092]"""
import json, os, re, subprocess, sys, time, mq, radio as r, trial as t, endfilm as ef
label, want = sys.argv[1], sys.argv[2:]
def players(): return {f.split("PersistentLevel.")[-1]: a for c, f, a in mq.find("CutscenePlayer_", 60) if c == "SHCutscenePlayer" and "EastCity_06" in f and "Default__" not in f}
t.raw_head(0.0); t.james(-2800.0, 40700.0, 115.0); e = time.time() + 20
while len(players()) < 3 and time.time() < e: time.sleep(1.0)
time.sleep(2.0); pl = players()
said = ef.obs("start", "SHProto-Win64-Shipping.exe", label, "--game", "silent-hill-2-remake-vr", "--fps", "60"); time.sleep(1.2); marks = []
since = lambda m: [l for l in open(t.LOG, "rb").read()[m:].decode("utf-8", "replace").split("\n") if "sh2vr]" in l]
try:
    for n in want:
        a = pl["SH" + n]; t.james(-2800.0, 40700.0, 115.0); time.sleep(0.5); r.setf(a, "bPlayOnlyOnce", False); r.setf(a, "bPlayedOnce", False); m = t.mark(); print("==", n, mq.call(a, "Activate"), flush=True); time.sleep(6.5)
        act = mq.field(a, "LevelSequenceActor"); print("  stop:", mq.call(mq.field(act["address"], "SequencePlayer")["address"], "GoToEndAndStop") if isinstance(act, dict) else act); time.sleep(1.8)
        for l in since(m):
            if "cutfade" in l or "cutscreen" in l or "cutevent" in l: print("  ", l[12:23], l[l.find("sh2vr]") + 7:][:230])
        p = next((ef.clock(l) for l in since(m) if "cutevent" in l and ", play (" in l), None)
        if p: marks.append(["%s-%s-start" % (label, n), p])
        p = next((ef.clock(l) for l in since(m) if "cutevent" in l and ", stop (" in l), None)
        if p: marks.append(["%s-%s-end" % (label, n), p])
finally:
    said = ef.obs("stop"); clips = re.findall(r"([A-Za-z]:[^\n]*?\.mp4)", said)
sec = ([c for c in clips if "_second_" in c] or clips)[0]; ln = float(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", sec], capture_output=True, text=True).stdout.strip()); beg = os.path.getmtime(sec) - ln
for n, s in marks:
    if n.endswith("-end"): print(n, ef.sheet(sec, beg, s, n)); continue
    ef.sheet(sec, beg, s, n, 0.1, 5.0, 4); f = ef.frames(sec, s - beg - 0.1, 2.5); m = f.reshape(len(f), -1); mean, sd = m.mean(1), m.std(1)
    b = next((k for k in range(len(f)) if mean[k] < 0.7), None); plain = [k for k in range(b or 0) if sd[k] < 3 and mean[k] > 5]; up = next((k for k in range(b or 0, len(f)) if mean[k] > 0.7), len(f))
    print(n, "NO BLACK" if b is None else "%s: plain light frames before the black: %d; black %.2f s" % ("FAIL" if plain else "CLEAN", len(plain), (up - b) / 60))
