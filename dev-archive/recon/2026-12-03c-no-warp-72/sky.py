"""sky.py: helpers for the sky-light search. look(tag) saves a picture of the game window and returns its mean brightness
   (0..255) and the mean of the brightest tenth; cmd() sends a console command."""
import json, os, subprocess, sys, time, urllib.request
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-03b-graded-bar"))
import ue
import numpy as np
from PIL import Image
S = os.path.dirname(os.path.abspath(__file__))
MOM = os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/menu-o-matic/menu_o_matic.py")
def cmd(c):
    return ue.post("/api/console/command", {"command": c})
def cvar(n):
    return ue.get("/api/console/cvar?name=" + n).get("float")
def look(tag, settle=4.0):
    time.sleep(settle)
    p = os.path.join(S, "sky_" + tag + ".png")
    subprocess.run([sys.executable, MOM, "look", "Silent Hill 2", p, "--scale", "0.4"], capture_output=True)
    a = np.asarray(Image.open(p).convert("L"), dtype=np.float32)
    top = np.sort(a.ravel())[-a.size // 10:]
    return round(float(a.mean()), 2), round(float(top.mean()), 2)
def find(cls, inside="PersistentLevel"):
    out = []
    for r in ue.get("/api/explorer/search?query=%s&limit=80" % cls)["results"]:
        n = r.get("fullName") or ""
        if "Default__" in n or inside not in n: continue
        out.append((r["address"], r.get("className"), n))
    return out
