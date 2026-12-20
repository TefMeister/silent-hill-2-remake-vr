"""hand.py x y z [seconds] [left]: hold the robot's right (or left) hand at a tracking-space point (metres, -z forward)
for N seconds through VR Bench, then print where the game's controller component is in the world."""
import os, sys, time, json
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import vb_input as I, vb_settings as S, ue
REST_L, REST_R = [-0.20, 1.20, -0.25], [0.15, 1.30, -0.20]
def hold(pr, pl, secs):
    t0 = time.time()
    while time.time() - t0 < secs:
        inp = I.Input().mode(poses="set", buttons="set")
        inp.hand(S.HAND_RIGHT, grip=I.pose_from_ypr(pr, 0, 0), aim=I.pose_from_ypr(pr, 0, 0), squeeze=0.0, trigger=0.0, a=False, b=False)
        inp.hand(S.HAND_LEFT, grip=I.pose_from_ypr(pl, 0, 0), aim=I.pose_from_ypr(pl, 0, 0), squeeze=0.0, trigger=0.0, x=False, y=False, menu=False)
        I.write(inp); time.sleep(0.01)
def ctrl_world():
    out = {}
    for o in ue.get("/api/explorer/objects_by_class?className=/Script/HeadMountedDisplay.MotionControllerComponent&limit=20")["results"]:
        if "Default__" in o["fullName"]: continue
        src = ue.field(o["address"], "MotionSource")
        out[o["fullName"][-50:] + " " + json.dumps(src)[:60]] = ue.call(o["address"], "K2_GetComponentLocation").get("result")
    return out
if __name__ == "__main__":
    p = [float(v) for v in sys.argv[1:4]]; secs = float(sys.argv[4]) if len(sys.argv) > 4 else 1.5
    left = len(sys.argv) > 5 and sys.argv[5] == "left"
    hold(REST_R if left else p, p if left else REST_L, secs)
    for k, v in ctrl_world().items(): print(k, v)
