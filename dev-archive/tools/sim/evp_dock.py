"""evp_dock.py <row> [pull cm] -- Silent Hill 2 on the OpenXR Simulator with VR Bench: the robot's LEFT hand takes a part
that the GAME's own hand code docks a hand on (the tommy gun's bolt knob, the sawn-off's lever), pulls it, and lets go.
Checks that Enhanced VR Presence's shared half is TOLD (b264, SH2-105):
    LG at the part: the hand's spot is the row's own word, and the half places nothing (the state's held_off_cm is -1:
    the game's own hand code has the hand);
    the controller pulled back along the barrel with LG held: the state's part is pulled "by the hand", and how far;
    LG let go: the hand is free again.
The gun must be in the right hand already (tools/sim/draw.py). For the tommy gun's bolt the knob only takes a hand while
the bolt is OWED: say so first with  python tools/sim/bridge.py set evp.test_owe_bolt 1  (a testing aid).
Enhanced VR Presence must be closed (the test speaks the app's evp.json itself, nothing held).
One writer at a time for VR Bench's input. Read the header, do not run it with --help. 2027-01-01."""
import math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp_grab as G


def forward(s):      # the gun's forward in the room (gun_w = place + turn x y z w; forward = its own +z)
    x, y, z, w = s["gun_w"][3:7]
    return [2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)]


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    row = sys.argv[1]
    pull_m = (float(sys.argv[2]) if len(sys.argv) > 2 else 9.0) / 100.0
    w = G.Words(); w.start()
    try:
        G.glide(G.REST_L, 1.0)
        time.sleep(0.8)
        s = G.state()
        z = next((z for z in s.get("zones", []) if z["id"] == row), None)
        if z is None or "lhand_w" not in s or "gun_w" not in s:
            sys.exit("no row %r on the gun in hand (rows: %s), or no left hand / gun in the state" % (row, ", ".join(x["id"] for x in s.get("zones", []))))
        off = [s["lhand_w"][i] - G.REST_L[i] for i in range(3)]
        goal = [z["w"][i] - off[i] for i in range(3)]
        fwd = forward(s)
        print("the row %s (%s): its middle in the room %.3f %.3f %.3f; the gun's forward %.2f %.2f %.2f" % (row, z["label"], z["w"][0], z["w"][1], z["w"][2], fwd[0], fwd[1], fwd[2]))
        G.glide(goal, 2.0)
        time.sleep(0.5)
        G.glide(goal, 0.8, lg=True)
        time.sleep(0.4)
        t = G.state()
        spot, label = t.get("lspot"), z["label"].lower()
        held = t.get("held_off_cm", [-1, -1])[0]
        G.check(spot == label, "LG at the part: the hand's spot is the row's own ('%s')" % spot, (spot, label))
        G.check(held < 0 and t.get("dock") == 1, "and the GAME's own hand code has the hand: the half places nothing (held_off %.1f, dock %s)" % (held, t.get("dock")), (held, t.get("dock")))
        back = [goal[i] - fwd[i] * pull_m for i in range(3)]
        seen = []
        G.glide(back, 2.0, lg=True, watch=lambda t: seen.append(((t.get("part") or {}).get("p", 0), (t.get("part") or {}).get("by"), t.get("lspot"))))
        time.sleep(0.5)
        t = G.state()
        p = t.get("part") or {}
        seen.append((p.get("p", 0), p.get("by"), t.get("lspot")))
        top = max(v for v, _, _ in seen)
        print("      (the part on the way: %s)" % " ".join("%.2f" % v for v, _, _ in seen[::3]))
        G.check(top > 0.5 and any(b == "hand" for _, b, _ in seen), "pulled %.0f cm back along the barrel, LG held: the part %s is pulled by the hand (%.2f at the most)" % (pull_m * 100, p.get("joint"), top), seen[-3:])
        G.check(all(sp == label for _, _, sp in seen if sp), "and the hand's spot stayed '%s' the whole pull" % label, sorted(set(sp for _, _, sp in seen if sp)))
        G.glide(goal, 1.5, lg=True)
        G.glide(goal, 0.6, lg=False)
        time.sleep(0.4)
        t = G.state()
        G.check(t.get("lspot") != label or (t.get("lspot") or "").startswith("ready at"), "LG let go: the hand is off the part (spot '%s')" % t.get("lspot"), t.get("lspot"))
        G.glide(G.REST_L, 1.0)
    finally:
        w.on = False
    print("%d PASS, %d FAIL" % (sum(G.results), len(G.results) - sum(G.results)))
    sys.exit(0 if all(G.results) else 1)


if __name__ == "__main__":
    main()
