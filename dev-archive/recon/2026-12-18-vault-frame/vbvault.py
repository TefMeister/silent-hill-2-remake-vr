"""vbvault.py: one vault on the pretend headset with the head turned, for the stray frame after a vault ([ID SH2-008]).

James is put at the window Tefa vaulted through on 2026-12-18 (the town, x -9806, y 31141 <-> 31310), the pretend
head is turned, Quest A is pressed through VR Bench (switched on before the start), and the log's lines about the move
and the injector's turn offset are printed.

    vbvault.py a                 one Quest A press
    vbvault.py stick X Y SECS    the left stick
    vbvault.py lines [N]         the log's last N lines about moves, the offset watch and the script's own lines
"""
import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import vb_input as V, vb_settings as S

LOG = os.path.join(os.environ.get("APPDATA", ""), "UnrealVRMod", "SHProto-Win64-Shipping", "log.txt")


def send(**kw):
    inp = V.Input().mode(poses="pass", buttons="set")
    for h, d in kw.items(): inp.hand(S.HAND_LEFT if h == "left" else S.HAND_RIGHT, **d)
    V.write(inp)


def release():
    send(left=dict(stick=(0, 0), trigger=0), right=dict(stick=(0, 0), trigger=0, a=False))


def lines(n=40):
    keep = ("traversalview: James began", "the move is over", "JUMPED", "after the offset jumped", "lua:", "pressed: Quest A")
    out = [l for l in open(LOG, encoding="utf-8", errors="replace") if any(k in l for k in keep)]
    for l in out[-n:]:
        print(l.rstrip().replace("[UnrealVR] [info] [Plugin] [sh2vr] ", "")[12:300])


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[:1] == ["a"]:
        send(right=dict(a=True)); time.sleep(0.25); release()
    elif a[:1] == ["stick"]:
        send(left=dict(stick=(float(a[1]), float(a[2])))); time.sleep(float(a[3])); release()
    elif a[:1] == ["lines"]:
        lines(int(a[1]) if len(a) > 1 else 40)
    else:
        print(__doc__)


# --- the connector (the UEVR MCP plugin's own HTTP door), for James's place ---
import json, urllib.request
API = "http://localhost:8899/api/"


def call(path, body=None):
    req = urllib.request.Request(API + path, data=None if body is None else json.dumps(body).encode(), headers={"Content-Type": "application/json"})
    return json.loads(urllib.request.urlopen(req, timeout=10).read().decode())


def pawn():
    return call("player")["pawn"]["address"]


def where():
    p = pawn()
    l = call("explorer/method", {"address": p, "methodName": "K2_GetActorLocation"})["result"]
    r = call("explorer/method", {"address": p, "methodName": "K2_GetActorRotation"})["result"]
    return l["x"], l["y"], l["z"], r["y"]


if __name__ == "__main__" and sys.argv[1:2] == ["where"]:
    print("James at %.0f %.0f %.0f facing %.1f" % where())
