"""watch.py ENEMY SECONDS [keep_m]: stand by an enemy and count what it does. Every 0.2 s: the enemy's current attack
(its MaiAttacker._CurrentAttack, by object name), and from the plugin's log the grab recorder's lines (grabwatch:).
keep_m > 0: the enemy is put back that many metres in front of James whenever it is further than 2 x that (so a
wandering enemy keeps trying). Prints one line per attack start and a count at the end. God mode is the caller's job."""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
import ue, unpause
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")


def attacker(enemy):
    return ue.get("/api/explorer/object?address=%s" % enemy)["fields"]["MaiAttacker"]["address"]


def current(att):
    v = ue.field(att, "_CurrentAttack")
    v = v.get("value", v)
    if not v or not isinstance(v, dict) or not v.get("address"): return None
    return (v.get("fullName") or v.get("className") or "?").split(".")[-1] + " (" + v.get("className", "?") + ")"


def main(enemy, secs, keep):
    att = attacker(enemy); pos = os.path.getsize(LOG)
    p = ue.pawn(); health = ue.get("/api/explorer/object?address=%s" % p)["fields"]["Health"]["address"]; counts = {}; last = None; t0 = time.time(); grabs = 0
    while time.time() - t0 < secs:
        try: c = current(att)
        except Exception as e: c = last
        if c != last:
            if c: counts[c] = counts.get(c, 0) + 1; print("%6.1f s  %s" % (time.time() - t0, c), flush=True)
            last = c
        try:
            hv = ue.field(health, "HealthValue").get("value")
            if isinstance(hv, (int, float)) and hv < 95: ue.call(health, "SHDebug_Character_Health_FakeHeal", {"Value": 100})
            if unpause.paused(): print("%6.1f s  PAUSED, unpausing" % (time.time() - t0), flush=True); unpause.main() if hasattr(unpause, "main") else ue.call(unpause.gs, "SetGamePaused", {"WorldContextObject": ue.pawn(), "bPaused": False})
        except Exception: pass
        if keep > 0:
            a = ue.loc(p); b = ue.loc(enemy)
            if a[0] is not None and b[0] is not None:
                d = ((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) ** 0.5
                if d > keep * 200: ue.setloc(enemy, a[0] + keep * 100, a[1], a[2])
        time.sleep(0.2)
    with open(LOG, "rb") as f: f.seek(pos); new = f.read().decode("utf-8", "replace")
    for l in new.splitlines():
        if "grabwatch:" in l: grabs += 1; print("   " + l[26:260])
    print("attacks:", counts, "| grabwatch lines:", grabs)


if __name__ == "__main__":
    main(sys.argv[1], float(sys.argv[2]), float(sys.argv[3]) if len(sys.argv) > 3 else 0.0)
