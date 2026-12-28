"""flashwatch.py <out folder> <minutes> : ONLY LOOKS, changes nothing [ID SH2-179, F-753]. Takes a series of eye pictures as it is,
then waits for the person to change the game's quality rows in the menu; after every change, once the game is out of the menu,
another series. Ends by itself after the series with Shaders AND Shadows on High, or when the minutes are up."""
import json, os, sys, time, urllib.request, warnings
warnings.simplefilter("ignore")
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import eyeshot
import numpy as np
from PIL import Image
out, minutes = sys.argv[1], float(sys.argv[2]); os.makedirs(out, exist_ok=True)
SHADERS, SHADOWS = "r.Lumen.TranslucencyReflections.FrontLayer.Allow", "r.Shadow.CSM.MaxCascades"   # Medium 0 and 2, High 1 and 3
WATCH = (SHADERS, SHADOWS, "r.LumenScene.SurfaceCache.CardCaptureRefreshFraction", "r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget")
LOG = os.path.join(eyeshot.PROFILE, "log.txt")
N, COLS, ROWS = 16, 32, 10   # pictures in a series; tiles over the whole double picture

def value(name):
    try: return json.load(urllib.request.urlopen("http://127.0.0.1:8899/api/console/cvar?name=" + name, timeout=4)).get("float")
    except Exception: return None

def values(): return tuple(value(n) for n in WATCH)

def last_line(word):
    with open(LOG, "rb") as f:
        f.seek(0, 2); f.seek(max(0, f.tell() - 60000)); t = f.read().decode("utf-8", "replace").splitlines()
    return next((l for l in reversed(t) if word in l), "")

def series(name):
    shots, t0 = [], time.time()
    while len(shots) < N and time.time() - t0 < 45:
        if eyeshot.take(1.0):
            im = Image.open(eyeshot.BMP).convert("RGB"); im.load(); shots.append(np.asarray(im).astype(float).mean(2))
            im.save(os.path.join(out, f"{name}-{len(shots):02d}.jpg"), quality=90)
    if len(shots) < 3: print(name, "too few pictures:", len(shots), flush=True); return
    a = np.stack(shots); h, w = a.shape[1] // ROWS, a.shape[2] // COLS
    t = a[:, :h * ROWS, :w * COLS].reshape(len(a), ROWS, h, COLS, w).mean((2, 4))
    np.save(os.path.join(out, name + "-tiles.npy"), t.astype("float32"))
    rng = t.max(0) - t.min(0); top = np.argsort(rng.ravel())[::-1][:4]; half = a.shape[2] // 2
    print(time.strftime("%H:%M:%S"), name, f"{len(a)} pictures in {time.time() - t0:.0f} s; whole eye L", np.round(a[:, :, :half].mean((1, 2)), 1).tolist(),
          "R", np.round(a[:, :, half:].mean((1, 2)), 1).tolist())
    print("   tiles that move most (row, column, lowest, highest):", [(int(i // COLS), int(i % COLS), round(float(t[:, i // COLS, i % COLS].min()), 1), round(float(t[:, i // COLS, i % COLS].max()), 1)) for i in top],
          "median range", round(float(np.median(rng)), 2))
    print("  ", last_line("place: James")[60:150], flush=True)

seen = values(); print(time.strftime("%H:%M:%S"), "as it is:", seen, flush=True); series("0-as-it-is")
end, k = time.time() + minutes * 60, 0
while time.time() < end:
    time.sleep(2.0); now = values()
    if None in now or now == seen: continue
    time.sleep(2.0); now = values()
    if None in now: continue
    print(time.strftime("%H:%M:%S"), "changed:", now, flush=True); mark = last_line("alive:"); seen = now
    while time.time() < end and (last_line("alive:") == mark or "paused no" not in last_line("alive:")): time.sleep(1.0)
    k += 1; series(f"{k}-shaders{now[0]:g}-cascades{now[1]:g}")
    if now[0] == 1 and now[1] == 3: print("both on High: done", flush=True); break
else: print(time.strftime("%H:%M:%S"), "time is up", flush=True)
