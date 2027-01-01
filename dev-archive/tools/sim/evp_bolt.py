"""evp_bolt.py -- Silent Hill 2 on the OpenXR Simulator with VR Bench: Enhanced VR Presence's hold of the RIGHT hand on
the hunting rifle's bolt (b265, SH2-105). The rifle hangs on the right hand, so the game locks it to the LEFT controller
for as long as the app holds the row (rhbolt.cpp's lock, by nobody's buttons), and only then places the right hand.
The test speaks the app's words (hand on the row `bolt`) and moves the robot's left hand:
    the right hand is PLACED (the state's right_not_placed is false, the spot is "bolt");
    the rifle follows the left controller (brought 20 cm toward the body: the rifle comes with it);
    with the bolt inside the arm's reach (the state's held_reach under 1) the hand ends ON its hold;
    the Moves slider at the end (bolt-rack, step 60): the row rides 8 cm back and the hand stays on it;
    let go: the rifle is back in the right hand where it was, the right hand is its controller's again.
The pretend body stands far behind the pretend head: at rest the bolt is 1.18 arm lengths from the right shoulder, so
the first look is expected to be out of reach (said, not judged).
The rifle must be in hand (tools/sim/draw.py left shoulder). Enhanced VR Presence must be closed.
One writer at a time for VR Bench's input. Read the header, do not run it with --help. 2027-01-01."""
import json, math, os, sys, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp_grab as G

ROW, MOVE = "bolt", "bolt-rack"
IN_M, HELD_OFF_MAX_CM, RIDE_CM, BACK_EPS_M = 0.20, 2.0, 8.0, 0.01
say = {"fly": False, "puppet": False, "lg": False, "move": "", "zone": "", "step": 0}
on = True


def words():
    while on:
        try:
            with open(os.path.join(G.DATA, "evp.json"), "w", encoding="utf-8") as f:
                json.dump(say, f)
        except OSError:
            pass
        time.sleep(0.3)


def dist(a, b):
    return math.sqrt(sum((a[i] - b[i]) ** 2 for i in range(3)))


def row_at(t):
    return next(z["w"] for z in t["zones"] if z["id"] == ROW)


def main():
    global on
    threading.Thread(target=words, daemon=True).start()
    try:
        G.glide(G.REST_L, 1.0)
        time.sleep(1.2)
        t = G.state()
        if t.get("gunname") != "Hunting Rifle":
            sys.exit("the hunting rifle is not in hand (gun: %r)" % t.get("gunname"))
        gun0 = t["gun_w"][:3]
        say.update(puppet=True, zone=ROW)
        time.sleep(2.0)
        t = G.state()
        G.check(t.get("rspot") == "bolt" and not t.get("right_not_placed") and t.get("held_off_cm", [-1, -1])[1] >= 0, "the app's hand on the row 'bolt': the right hand is PLACED (spot '%s')" % t.get("rspot"), (t.get("rspot"), t.get("right_not_placed"), t.get("held_off_cm")))
        print("      (at rest: the hold is %.2f arm lengths from the right shoulder, the hand %.1f cm from it)" % (t.get("held_reach", [-1, -1])[1], t.get("held_off_cm", [-1, -1])[1]))
        G.check(dist(t["gun_w"][:3], gun0) < BACK_EPS_M, "the lock takes the rifle where it is: it has not moved (%.1f cm)" % (dist(t["gun_w"][:3], gun0) * 100), (gun0, t["gun_w"][:3]))
        G.glide([G.REST_L[0], G.REST_L[1], G.REST_L[2] + IN_M], 1.5)
        time.sleep(2.5)
        t = G.state()
        moved = [t["gun_w"][i] - gun0[i] for i in range(3)]
        G.check(abs(moved[2] - IN_M) < 0.02 and abs(moved[0]) < 0.02 and abs(moved[1]) < 0.02, "the left controller brought %.0f cm toward the body: the rifle came with it (%.1f cm)" % (IN_M * 100, moved[2] * 100), moved)
        reach, off = t.get("held_reach", [-1, -1])[1], t.get("held_off_cm", [-1, -1])[1]
        G.check(0 < reach < 1.0 and 0 <= off <= HELD_OFF_MAX_CM, "the bolt inside the arm's reach (%.2f arm lengths): the right hand ends ON its hold (%.1f cm from it)" % (reach, off), (reach, off))
        home = row_at(t)
        say.update(move=MOVE, step=60, lg=True)
        time.sleep(1.8)
        t = G.state()
        rode = dist(row_at(t), home) * 100
        off = t.get("held_off_cm", [-1, -1])[1]
        p = t.get("part", {})
        G.check(abs(rode - RIDE_CM) < 0.5 and p.get("by") == "app" and abs(p.get("p", 0) - 1) < 0.02, "the Moves slider at the end: the bolt's row rides %.1f cm back, pulled by the app" % rode, (rode, p))
        G.check(0 <= off <= HELD_OFF_MAX_CM + 1.0 or t.get("held_reach", [-1, -1])[1] >= 1.0, "and the right hand is still on it (%.1f cm from its hold; %.2f arm lengths)" % (off, t.get("held_reach", [-1, -1])[1]), (off, t.get("held_reach")))
        say.update(puppet=False, zone="", move="", step=0, lg=False)
        time.sleep(1.5)
        G.glide(G.REST_L, 1.0)
        time.sleep(1.2)
        t = G.state()
        G.check(t.get("rspot") == "grip" and t.get("held_off_cm", [-1, -1])[1] < 0, "let go: the right hand is its controller's again (spot '%s')" % t.get("rspot"), (t.get("rspot"), t.get("held_off_cm")))
        G.check(dist(t["gun_w"][:3], gun0) < BACK_EPS_M, "and the rifle is back in the right hand where it was (%.1f cm from there)" % (dist(t["gun_w"][:3], gun0) * 100), (gun0, t["gun_w"][:3]))
    finally:
        say.update(puppet=False, zone="", move="", step=0, lg=False)
        time.sleep(0.7)
        on = False
    print("%d PASS, %d FAIL" % (sum(G.results), len(G.results) - sum(G.results)))
    sys.exit(0 if all(G.results) else 1)


if __name__ == "__main__":
    main()
