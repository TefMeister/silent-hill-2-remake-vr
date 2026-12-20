"""vbwalk.py sx sy secs: hold VR Bench's LEFT thumbstick at (sx, sy) for secs with both hands at rest; print James's place."""
import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-03b-graded-bar"))
import vb_input as I, vb_settings as S, ue
REST_L, REST_R = [-0.20, 1.20, -0.25], [0.15, 1.30, -0.20]
def hold(stick, secs):
    t0 = time.time()
    while time.time() - t0 < secs:
        inp = I.Input().mode(poses="set", buttons="set")
        inp.hand(S.HAND_RIGHT, grip=I.pose_from_ypr(REST_R, 0, 0), aim=I.pose_from_ypr(REST_R, 0, 0), squeeze=0.0, trigger=0.0, stick=[0, 0])
        inp.hand(S.HAND_LEFT, grip=I.pose_from_ypr(REST_L, 0, 0), aim=I.pose_from_ypr(REST_L, 0, 0), squeeze=0.0, trigger=0.0, stick=stick)
        I.write(inp); time.sleep(0.01)
sx, sy, secs = float(sys.argv[1]), float(sys.argv[2]), float(sys.argv[3])
print("before", [round(v) for v in ue.loc(ue.pawn())])
t = time.time()
while time.time() - t < secs:
    hold([sx, sy], 1.0); print("%.0f s" % (time.time() - t), [round(v) for v in ue.loc(ue.pawn())], flush=True)
hold([0, 0], 0.3)
