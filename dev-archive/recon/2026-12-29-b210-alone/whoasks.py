"""whoasks.py [gc]   in a running game: which objects ask the game mode for a manager in their tick (exe + 0x2AD2A80 and 0x2AD1E80), whose are
they, and does each one's world have a game mode? Then with `gc`: the console's `obj gc` five times, 3 s apart, looked at again after each.
Reads by the connector (port 8899); only `gc` does anything to the game. [ID SH2-145, F-668]"""
import json, os, sys, time, urllib.parse
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(H, "..", "2026-12-03b-graded-bar"))
import ue
TABLES = {0x672CB60: "2AD2A80 (the crash of SH2-145)", 0x6725948: "2AD1E80 (the crash of SH2-079)"}


def parts():
    out = {}
    for q in ("Subcomp", "CmbSubcomp"):
        try:
            for r in ue.get("/api/explorer/search?query=%s&limit=400" % q)["results"]: out[r["address"]] = r
        except Exception as e: print("search", q, "failed:", str(e)[:80])
    return list(out.values())


def alive():
    try: return bool(ue.get("/api/player"))
    except Exception: return False


def show():
    p = parts(); by = {}
    for r in p: by.setdefault(r.get("className", "?"), []).append(r.get("fullName", "?"))
    print(time.strftime("%H:%M:%S"), len(p), "parts in memory")
    for c in sorted(by):
        live = [n for n in by[c] if "Default__" not in n]
        if live: print("   %-44s %d: %s" % (c, len(live), "; ".join(sorted({n.split("PersistentLevel.")[-1][:90] for n in live}))[:260]))


if __name__ == "__main__":
    show()
    if "gc" in sys.argv:
        for i in range(5):
            ue.post("/api/console/command", {"command": "obj gc"}); time.sleep(3.0)
            print(time.strftime("%H:%M:%S"), "obj gc", i + 1, "the game", "is there" if alive() else "DOES NOT ANSWER", flush=True)
            if not alive(): break
        show()
