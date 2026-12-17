"""vbwalk.py: the pretend controllers' sticks and buttons through VR Bench (the layer must be switched on before the
start: `vrbench.py start <the game's exe>`). The hands' poses are passed through (the simulator's own), only buttons
and sticks are set. 2026-12-17: the connector's pad, its keys and the game's own movement call could not move James;
in VR the game's pad is UEVR's, fed from the VR controllers, so the stick has to come from them.

    vbwalk.py trigger            one right trigger pull (passes PRESS ANY BUTTON TO PLAY)
    vbwalk.py stick X Y SECS     the left stick held (Y 1 = forward), then let go
    vbwalk.py release            everything let go (the file written with no hands = the runtime's own answer)
"""
import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import vb_input as V, vb_settings as S


def send(**kw):
    inp = V.Input().mode(poses="pass", buttons="set")
    for h, d in kw.items(): inp.hand(S.HAND_LEFT if h == "left" else S.HAND_RIGHT, **d)
    V.write(inp)


def release():
    send(left=dict(stick=(0, 0), trigger=0), right=dict(stick=(0, 0), trigger=0))


def trigger():
    send(right=dict(trigger=1.0)); time.sleep(0.3); release()


def stick(x, y, secs, run=False):
    send(left=dict(stick=(x, y), stick_click=run)); time.sleep(secs); release()


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[0] == "trigger": trigger()
    elif a[0] == "stick": stick(float(a[1]), float(a[2]), float(a[3]))
    else: release()
    print("done", a, flush=True)
