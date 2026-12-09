"""grabsoff.py [show|off|on]: every live grab attack on James (objects of AISynchroAttack_C and its children, the
Maria ones left out). show = name, range, cone; off = the attack's own SetAttackRange with a range no distance is in
(the old range kept in grabsoff_saved.json); on = put the saved ranges back."""
import json, os, sys, urllib.parse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
import ue
CLS = "BlueprintGeneratedClass /Game/Game/AI/Attacks/AISynchroAttack.AISynchroAttack_C"
SAVE = os.path.join(HERE, "grabsoff_saved.json")
NEVER = {"LowerBound": {"Type": 1, "Value": -2.0}, "UpperBound": {"Type": 1, "Value": -1.0}}


def grabs():
    r = ue.get("/api/explorer/objects_by_class?className=%s&limit=400" % urllib.parse.quote(CLS, safe="")).get("results", [])
    return [x for x in r if "PersistentLevel." in x["fullName"] and "Maria" not in x["className"]]


def rng(a):
    v = ue.field(a, "_AttackRange"); return v.get("value", v)


def main(mode):
    saved = json.load(open(SAVE)) if os.path.exists(SAVE) else {}
    if mode in ("off", "on"):
        o = ue.get("/api/explorer/object?address=%s" % grabs()[0]["address"])
        print([m for m in o["methods"] if isinstance(m, dict) and m.get("name") == "SetAttackRange"])
    for x in grabs():
        a = x["address"]; name = x["fullName"].split("PersistentLevel.")[1]
        if mode == "off":
            if a not in saved: saved[a] = rng(a)
            print(name, ue.call(a, "SetAttackRange", {"Min": -2.0, "Max": -1.0}), "->", json.dumps(rng(a)))
        elif mode == "on" and a in saved:
            print(name, ue.call(a, "SetAttackRange", {"Min": saved[a]["LowerBound"]["Value"], "Max": saved[a]["UpperBound"]["Value"]}), "->", json.dumps(rng(a)))
        else:
            print(name, json.dumps(rng(a)))
    if mode == "off": json.dump(saved, open(SAVE, "w"), indent=1)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "show")
