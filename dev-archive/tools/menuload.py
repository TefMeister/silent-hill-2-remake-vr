"""menuload.py <named save> : the RUNNING game goes to its own main menu and loads another of our named saves, no restart
(about 100 s saved each time). Only while saveswap has a swap in force: the real saves are in its copy, and quit.sh puts
them back checked by hash. The game must run on the pretend headset with the UEVR connector (port 8899).
2026-12-29, SH2-149 step 7: the same save has to be loaded from DISK several times."""
import glob, json, os, subprocess, sys, time, urllib.parse, urllib.request
import saveswap as sw
B = "http://127.0.0.1:8899/api/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=6))
def post(p, d): return json.load(urllib.request.urlopen(urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"}), timeout=10))
def call(a, n, args=None): return post("explorer/method", {"address": a, "methodName": n, "args": args or {}}).get("result")
def pawn():
    try: p = get("player")["pawn"]; return (p.get("className") or p.get("class") or "?", p["address"])
    except Exception: return None
def menu():
    try: return next((r["address"] for r in get("explorer/search", query="MainMenuWidget_BP_C /Engine/Transient", limit=5)["results"] if r["className"] == "MainMenuWidget_BP_C"), None)
    except Exception: return None


def main():
    if len(sys.argv) != 2: sys.exit(__doc__)
    if not os.path.exists(sw.MARK): sys.exit("menuload: no swap in force: start the run with startsim.sh, so the real saves are safe first")
    src = sw.named_file(sys.argv[1])
    if not os.path.exists(src): sys.exit("menuload: no named save %r" % sys.argv[1])
    t0 = time.time(); old = pawn(); gi = get("explorer/objects_by_class", className="/Script/SHProto.SHGameInstance", limit=5)["results"][0]["address"]
    if menu() is None: call(gi, "BackToMainMenu")
    m = None
    while time.time() - t0 < 60 and m is None: time.sleep(0.7); m = menu()
    if m is None: sys.exit("menuload: no main menu after 60 s; pawn %s" % (pawn(),))
    data = open(src, "rb").read(); n = 0
    for f in glob.glob(os.path.join(sw.save_dir(), "SaveGameData_*.sav")): open(f, "wb").write(data); n += 1
    print("main menu after %.0f s; %r put over %d slots" % (time.time() - t0, sys.argv[1], n)); time.sleep(2.0)
    call(m, "ContinueGame", {"Movie": None, "NonSkippableLen": 0}); t1 = time.time(); seen = None; pressed = 0
    while time.time() - t1 < 90:
        time.sleep(0.7); p = pawn()
        if not p or "SHCharacterPlay" not in p[0] or p == old: continue
        seen = seen or time.time()
        if time.time() - seen > 4 + 5 * pressed and pressed < 3: post("input/key", {"key": "enter", "eventType": "tap"}); pressed += 1
        if time.time() - seen > 13: break
    if seen is None: sys.exit("menuload: James did not come within 90 s")
    print("James is there %.0f s after Continue (%.0f s in all)" % (seen - t1, time.time() - t0))
    print(subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "recon", "2026-12-03b-graded-bar", "unpause.py")], capture_output=True, text=True).stdout.strip())


if __name__ == "__main__": main()
