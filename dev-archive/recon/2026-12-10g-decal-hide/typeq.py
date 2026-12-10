"""typeq.py <Class path> <word> ...: the fields and functions of a game class whose names hold one of the words."""
import os, sys, json, urllib.parse
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(H, "..", "2026-12-03b-graded-bar"))
import ue
t = ue.get("/api/explorer/type?typeName=" + urllib.parse.quote(sys.argv[1]))
words = [w.lower() for w in sys.argv[2:]]
if "error" in t: print(t); sys.exit(1)
for kind in ("fields", "methods"):
    for f in t.get(kind, []):
        n = f.get("name", "")
        if not words or any(w in n.lower() for w in words): print(kind[:-1], json.dumps(f)[:700])
print("keys:", list(t.keys()), "super:", t.get("super"))
