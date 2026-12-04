"""bench.py: the robot hands for Silent Hill 2's holster and button tests (VR Bench's input file), b055.
   The simulator's head is taken as standing at HEAD, looking along -Z (its start pose); a spot is given as the mod's
   own table has it: cm right, up, forward of the head.

   python bench.py hands                    both hands in front, nothing pressed (the neutral file)
   python bench.py left  <right> <up> <fwd> [squeeze=1] [trigger=1] [menu=1] [a=1] [b=1] [x=1] [y=1] [stick_click=1] [yaw=deg] [pitch=deg] [hold_s]
   (yaw: + turns the hand to the left; it is kept only while given)
   python bench.py right <right> <up> <fwd> [squeeze=1] [trigger=1] [hold_s]
   python bench.py menu <seconds>           the left hand's menu button down that long, then up
   python bench.py pass                     hand the hands back to the runtime
   Each call writes the whole file: the other hand goes back to its neutral place, nothing pressed.
   After hold_s the pressed things are let go (the hand stays where it was put)."""
import os, sys, time
sys.path.insert(0, os.path.join(os.path.expanduser('~'), 'github-backups', '_lanes-next-wt', 'plugins', 'lanes', 'tools', 'vrbench'))
import vb_input as V
import vb_settings as S

HEAD = (0.0, float(os.environ.get('SH2_HEAD_Y', '1.6')), 0.0)
NEUTRAL = {S.HAND_LEFT: (-20.0, -30.0, 35.0), S.HAND_RIGHT: (20.0, -30.0, 35.0)}


def at(cm, yaw=0.0, pitch=0.0):
    r, u, f = cm
    return V.pose_from_ypr((HEAD[0] + r / 100.0, HEAD[1] + u / 100.0, HEAD[2] - f / 100.0), yaw, pitch)


def write(h=None, cm=None, **press):
    inp = V.Input().mode(poses="set", buttons="set")
    for hand in (S.HAND_LEFT, S.HAND_RIGHT):
        kw = dict(press) if hand == h else {}
        p = at(cm if (hand == h and cm is not None) else NEUTRAL[hand], kw.get('yaw', 0.0), kw.get('pitch', 0.0))
        inp.hand(hand, grip=p, aim=p, trigger=kw.get('trigger', 0.0), squeeze=kw.get('squeeze', 0.0), stick=(0.0, 0.0),
                 a=bool(kw.get('a', False)), b=bool(kw.get('b', False)), x=bool(kw.get('x', False)), y=bool(kw.get('y', False)),
                 menu=bool(kw.get('menu', False)), stick_click=bool(kw.get('stick_click', False)))
    V.write(inp)


def main():
    a = sys.argv[1:]
    if not a or a[0] == 'hands':
        write(); print('hands neutral'); return
    if a[0] == 'pass':
        V.write(V.Input().mode(poses="pass", buttons="pass")); print('passed back'); return
    if a[0] == 'menu':
        write(S.HAND_LEFT, None, menu=True); time.sleep(float(a[1])); write(); print('menu down', a[1], 's'); return
    h = S.HAND_LEFT if a[0] == 'left' else S.HAND_RIGHT
    cm = tuple(float(v) for v in a[1:4])
    press, hold = {}, None
    for t in a[4:]:
        if '=' in t:
            k, v = t.split('='); press[k] = float(v)
        else:
            hold = float(t)
    write(h, cm, **press)
    if hold is not None:
        time.sleep(hold); write(h, cm)
    print(a[0], cm, press, 'held %s s' % hold if hold is not None else '')


main()
