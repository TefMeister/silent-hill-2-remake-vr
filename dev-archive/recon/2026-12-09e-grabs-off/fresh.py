"""fresh.py OLD_ENEMY_ADDRESS: from the YOU DIED screen: one Enter, wait for a NEW enemy (another address than the old
one), and at once: its first-encounter tag off (the tag list's count lowered by one when that tag is the last one),
its grab attacks given a range no distance is in (grabsoff.py off). Prints what it did and how long after the reload,
and the enemy's chosen next attack. Writes the enemy's address to enemy.txt."""
import json, os, struct, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
import ue
TAG = "ai.anim.Attack.FirstEncounter"
TAG_OFFSET = 1840          # MaiCharacter._TagContainer (the connector's type listing, 2026-12-09)


def enemies():
    out = []
    try:
        d = ue.get("/api/explorer/objects_by_class?className=/Script/Mai.MaiAttackerComponent&limit=40")["results"]
        for x in d:
            if "PersistentLevel" in x["fullName"]:
                out.append((ue.call(x["address"], "GetOwner")["result"]["address"], x["address"]))
    except Exception: pass
    return out


def tags(e):
    return [x["TagName"] for x in ue.field(e, "_TagContainer").get("value")["GameplayTags"]]


def tag_off(e):
    t = tags(e)
    if TAG not in t: return "no first-encounter tag"
    if t[-1] != TAG: return "the tag is not the last one: left alone (%s)" % t
    a = "0x%X" % (int(e, 16) + TAG_OFFSET + 8)
    r = ue.post("/api/explorer/memory", {"address": a, "bytes": "%02X 00 00 00" % (len(t) - 1)})
    return "tag off: %s -> %s" % (str(r)[:60], tags(e))


def main(old):
    ue.post("/api/input/key", {"key": "enter", "eventType": "tap"}); t0 = time.time(); new = None
    while time.time() - t0 < 40 and not new:
        for e, att in enemies():
            if e.lower() != old.lower(): new = (e, att)
        time.sleep(0.15)
    if not new: print("no new enemy"); return
    e, att = new; open(os.path.join(HERE, "enemy.txt"), "w").write(e)
    print("new enemy %s %.1f s after the press" % (e, time.time() - t0))
    print(tag_off(e), "(%.1f s)" % (time.time() - t0))
    if os.path.exists(os.path.join(HERE, "grabsoff_saved.json")): os.remove(os.path.join(HERE, "grabsoff_saved.json"))
    out = subprocess.run([sys.executable, os.path.join(HERE, "grabsoff.py"), "off"], capture_output=True, text=True).stdout.splitlines()
    print("%d grab attacks' ranges emptied (%.1f s)" % (len(out) - 1, time.time() - t0))
    print("next attack:", ue.field(att, "_NextAttackName").get("value"))


if __name__ == "__main__":
    main(sys.argv[1])
