"""stick.py <secs> [x=1] : the right controller's stick held to the side (a smooth turn), both hands at rest. For SH2-197."""
import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import vb_input as I, vb_settings as S
def hold(secs, x=1.0):
    def put(s, dur):
        t0 = time.time()
        while time.time() - t0 < dur:
            i = I.Input().mode(poses="set", buttons="set"); i.hand(S.HAND_RIGHT, grip=I.pose_from_ypr([0.15, 1.30, -0.20], 0, 0), stick=(s, 0.0)); i.hand(S.HAND_LEFT, grip=I.pose_from_ypr([-0.20, 1.20, -0.25], 0, 0), stick=(0.0, 0.0)); I.write(i); time.sleep(0.02)
    put(x, secs); put(0.0, 0.3)
if __name__ == "__main__": hold(float(sys.argv[1]), float(sys.argv[2]) if len(sys.argv) > 2 else 1.0)
