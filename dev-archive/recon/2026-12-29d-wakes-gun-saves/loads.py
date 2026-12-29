"""loads.py <n> : n plain saves and loads (ReloadGame), nothing else asked of the game while it loads; the head step's lines of each. Does the step survive? [F-781]"""
import sys, time, mq, trial as t
def t_alive():
    time.sleep(1.0)
    try: return bool(mq.james())
    except Exception: return False
def one():
    m = t.mark(); gi = mq.of("/Script/SHProto.SHGameInstance")[0]["address"]
    mq.call(gi, "ReloadGame", {"bSaveOnDisk": False, "Title": "loads", "GrabScreenShot": False, "Movie": None, "UnskipableLen": 0.0}); t0 = time.time()
    while time.time() - t0 < 25:
        time.sleep(0.25); L = t.since(m, "")
        if any("Exception occurred" in l for l in L) and not t_alive(): return "EXCEPTION", L
        if any("body fix 1:" in l for l in L):
            time.sleep(1.6); L = t.since(m, ""); return ("(a hiccup, survived) " if any("Exception occurred" in l for l in L) else "") + ("(MATERIAL MOVED) " if any("invisible material is gone" in l for l in L) else "") + " | ".join(l[l.find("body fix"):][:26] for l in L if "body fix" in l), L
    return "no body fix in 25 s", t.since(m, "")
for i in range(int(sys.argv[1]) if __name__ == "__main__" else 0):
    r, L = one(); print(time.strftime("%H:%M:%S"), "load", i + 1, r, flush=True)
    if r == "EXCEPTION":
        for l in [x for x in L if "sh2vr]" in x or "xception" in x][-8:]: print("   ", l[12:24], l[60:200])
        break
