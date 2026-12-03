"""series2.py <tag> <clips a setting> <distances, e.g. 2,4,7,1> <settings, e.g. 0,3,4 or 0,4:0.5:3:1.5> : THE STEADY MEASURE.
   For every distance: clips taken turn about over the settings, the enemy put at that distance on a line across the
   view each time (it then walks slowly sideways, drifting about 0.4 m a second), so every clip of one row is the same
   scene. A setting is the 10th number of sh2vr_warpscale.txt, optionally :growth:cap:near (12th, 13th, 14th number).
   A clip only counts when: nobody touched the PC during it, the game was not paused before or after, the enemy stayed
   within the row's band (start - 0.5 m to start + 1.2 m), and the recording holds real / made-up / real runs.
   Writes <tag>.tsv (one line a clip) and prints the means. Stops when someone uses the keyboard or mouse.
   Needs: the simulator's window on top (simtop.ps1), the game in play, enemy.txt (enemy.py new ...)."""
import ctypes, math, os, subprocess, sys, time
import numpy as np
import ue, unpause, enemy, score2 as sc

tag = sys.argv[1]; N = int(sys.argv[2]); DIST = [float(v) for v in sys.argv[3].split(",")]; SETS = sys.argv[4].split(",")
SECS = float(sys.argv[5]) if len(sys.argv) > 5 else 1.2
FILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "sh2vr_warpscale.txt")
X, Y, W, H = 1500, 560, 900, 280      # the strip of the screen the enemy crosses (the simulator's window at 3440 x 1440)
BAND = 1.0                            # a clip counts when the enemy stayed within this of the row's distance (metres)
SIDE = 0.6                            # the enemy starts this far to the right of the view's middle line (metres)
PARK = (6000.0, 44000.0, 110.0)


class LASTINPUT(ctypes.Structure): _fields_ = [("cbSize", ctypes.c_uint), ("dwTime", ctypes.c_uint)]
def idle_s():
    li = LASTINPUT(); li.cbSize = ctypes.sizeof(li); ctypes.windll.user32.GetLastInputInfo(ctypes.byref(li))
    return ((ctypes.windll.kernel32.GetTickCount() - li.dwTime) & 0xFFFFFFFF) / 1000.0


def set_file(s):
    p = s.split(":"); line = "1.0 0 0 1 1.0 0.004 1 0 1 %s 1" % p[0]
    if len(p) > 1: line += " " + " ".join(p[1:])
    open(FILE, "w").write(line + "\n"); time.sleep(2.3)      # the plugin reads the file once a second


def enemy_addr():
    e = open("enemy.txt").read().split()[0]
    if ue.loc(e)[0] is None:
        e, c = enemy.new(*PARK); open("enemy.txt", "w").write("%s %s\n" % (e, c)); time.sleep(1.0)
    return e


def place(e, P, d):      # the view looks down -Y from the pawn (the simulator's head turned 90 degrees left at the town start)
    ue.setloc(e, P[0] + SIDE * 100.0, P[1] - d * 100.0, 110.0)


def dist(e, P):
    a = ue.loc(e)
    return None if a[0] is None else math.hypot(a[0] - P[0], a[1] - P[1]) / 100.0


def grab(name):
    f = "clips/%s.mkv" % name
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "gdigrab", "-framerate", "120", "-draw_mouse", "0", "-offset_x", str(X), "-offset_y", str(Y),
                    "-video_size", "%dx%d" % (W, H), "-t", str(SECS), "-i", "desktop", "-c:v", "libx264rgb", "-qp", "0", "-preset", "ultrafast", f], check=True)
    return f


def unpack(name, f):
    p = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-i", f, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE)
    frames, made, prev = [], [], None
    while True:
        b = p.stdout.read(W * H * 3)
        if len(b) < W * H * 3: break
        a = np.frombuffer(b, np.uint8).reshape(H, W, 3)
        if prev is not None and np.array_equal(a, prev): continue
        prev = a; frames.append(a.copy())
        m = a[8:16, 14:36].astype(int)
        made.append(bool(m[..., 0].mean() > 200 and m[..., 2].mean() > 200 and m[..., 1].mean() < 60))
    os.remove(f)
    np.savez_compressed("clips/%s.npz" % name, frames=np.array(frames), made=np.array(made))


def clip(name, d):
    if unpause.paused(): subprocess.run([sys.executable, "unpause.py"], stdout=subprocess.DEVNULL)
    e = enemy_addr(); P = ue.loc(ue.pawn())
    place(e, P, d); time.sleep(0.45)
    d0 = dist(e, P); t_idle = idle_s()
    f = grab(name)
    d1 = dist(e, P); touched = idle_s() < t_idle        # the idle clock went back: a key or the mouse was used
    ue.setloc(e, *PARK)
    p = unpause.paused()
    unpack(name, f)
    s = sc.score(name)
    why = []
    if touched: why.append("the PC was used")
    if p: why.append("paused")
    if d0 is None or d1 is None: why.append("no enemy")
    elif not (abs(d0 - d) <= BAND + 9 and abs(d1 - d) <= BAND + 9): why.append("out of the band")
    if s is None: why.append("no runs")
    return s, d0, d1, why, touched


STAGE = (3067.24, 47232.5, 107.15)      # where James stands for every series (a reload puts him 1.8 m off, with a wind-blown bush inside the strip)
if "handseries" not in sys.argv[0]:
    _p = ue.loc(ue.pawn())
    if _p[0] is not None and math.hypot(_p[0] - STAGE[0], _p[1] - STAGE[1]) > 20: ue.setloc(ue.pawn(), *STAGE); time.sleep(1.0); print("James put back on the stage spot")
os.makedirs("clips", exist_ok=True)
out = open(tag + ".tsv", "a"); res = {}
if os.path.getsize(tag + ".tsv") == 0: out.write("clip\tdistance\tsetting\tok\tstart_m\tend_m\truns\todd\todd_median\todd_px\tcarried\trest\tmotion\twhy\n")
stop = False
for d in DIST:
    for k in range(N):
        for s_ in SETS:
            waited = 0
            while idle_s() < 15 and waited < 90: time.sleep(5); waited += 5      # a stray touch: wait for 15 quiet seconds
            if idle_s() < 15: print("someone is using the PC: stopped before the next clip"); stop = True; break
            set_file(s_)
            name = "%s_d%g_m%s_%d" % (tag, d, s_.replace(":", "-"), k)
            s, d0, d1, why, touched = clip(name, d)
            ok = not why
            row = [name, "%g" % d, s_, "ok" if ok else "VOID", "%.2f" % (d0 or -1), "%.2f" % (d1 or -1)]
            row += ["%d" % s["runs"], "%.4f" % s["odd"], "%.4f" % s["odd_median"], "%.2f" % s["odd_px"], "%.3f" % s["carried"], "%.4f" % s["rest"], "%.2f" % s["motion"]] if s else [""] * 7
            out.write("\t".join(row + ["; ".join(why)]) + "\n"); out.flush()
            print("%-22s %s %.1f->%.1f m | %s%s" % (name, "ok  " if ok else "VOID", d0 or -1, d1 or -1,
                  ("odd %.3f carried %.2f rest %.3f motion %.1f runs %d" % (s["odd"], s["carried"], s["rest"], s["motion"], s["runs"])) if s else "-", (" | " + "; ".join(why)) if why else ""), flush=True)
            if ok: res.setdefault((d, s_), []).append((s["odd"], s["carried"], s["rest"], s["motion"]))
        if stop: break
    if stop: break
set_file("0")
print("\ndistance  setting        n   odd mean (min .. max)      carried   rest    motion")
for d in DIST:
    for s_ in SETS:
        r = np.array(res.get((d, s_), []))
        if len(r): print("%5g m   %-12s %3d   %.3f (%.3f .. %.3f)     %.2f    %.3f    %.1f" % (d, s_, len(r), r[:, 0].mean(), r[:, 0].min(), r[:, 0].max(), np.nanmean(r[:, 1]), r[:, 2].mean(), r[:, 3].mean()))
        else: print("%5g m   %-12s   0" % (d, s_))
