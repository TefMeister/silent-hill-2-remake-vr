"""gcforce.py [times, 5]   in a running game: the engine's clean-up of unused objects, forced by its own function (KismetSystemLibrary.CollectGarbage),
and the settings that rule it. [ID SH2-145]"""
import json, os, sys, time
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(H, "..", "2026-12-03b-graded-bar"))
import ue
cv = lambda n: ue.get("/api/console/cvar?name=" + n)
if __name__ == "__main__":
    for n in ("gc.TimeBetweenPurgingPendingKillObjects", "gc.LowMemory.TimeBetweenPurgingPendingKillObjects", "gc.IncrementalBeginDestroyEnabled", "gc.AllowIncrementalReachability", "gc.PendingKillEnabled", "gc.NumRetriesBeforeForcingGC"):
        try: r = cv(n); print("  ", n, r.get("float", r.get("error", r)))
        except Exception as e: print("  ", n, str(e)[:60])
    lib = next(r["address"] for r in ue.get("/api/explorer/search?query=Default__KismetSystemLibrary&limit=5")["results"] if r["className"] == "KismetSystemLibrary")
    for i in range(int(sys.argv[1]) if len(sys.argv) > 1 else 5):
        t = time.time(); r = ue.call(lib, "CollectGarbage", {}); time.sleep(1.5)
        try: p = ue.get("/api/player").get("pawn", {}).get("address")
        except Exception as e: p = "NO ANSWER " + str(e)[:50]
        print(time.strftime("%H:%M:%S"), "CollectGarbage", i + 1, str(r)[:120], "%.2f s" % (time.time() - t - 1.5), "| James", p, flush=True)
