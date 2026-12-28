"""versions.py <out folder> <yaw> : the same view with four versions of the painted wires (sh2vr_wirepaint.txt, put back at the end):
off / as installed / the second pass beside the first / the second pass alone. A picture of each (eyeshot, full size) and
the mod's own frame time of its 5-second lines, each version seen twice (A B C D D C B A). [ID SH2-065]"""
import os, re, shutil, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import eyeshot, lookat
out, yaw = sys.argv[1], float(sys.argv[2])
F, LOG = os.path.join(eyeshot.PROFILE, "sh2vr_wirepaint.txt"), os.path.join(eyeshot.PROFILE, "log.txt")
keep = open(F, "rb").read(); base = keep.decode().strip()
V = {"off": None, "installed": base, "both": base + "\nafter 1\nruns 1\npart 1", "second": base + "\nafter 2\nruns 1\npart 1"}
os.makedirs(out, exist_ok=True); times = {k: [] for k in V}
lookat.turn(yaw)
try:
    for n in list(V) + list(V)[::-1]:
        if V[n] is None:
            if os.path.exists(F): os.remove(F)
        else: open(F, "w").write(V[n] + "\n")
        time.sleep(4); at = os.path.getsize(LOG); time.sleep(10.5)
        new = open(LOG, "rb").read()[at:].decode("utf-8", "replace")
        times[n] += [float(m) for m in re.findall(r"alive: frame \d+, ([\d.]+) ms", new)]
        if not os.path.exists(os.path.join(out, n + ".png")) and eyeshot.take(1.0):
            from PIL import Image
            Image.open(eyeshot.BMP).save(os.path.join(out, n + ".png"))
        print(time.strftime("%H:%M:%S"), n, times[n], flush=True)
finally:
    open(F, "wb").write(keep); lookat.turn(None)
