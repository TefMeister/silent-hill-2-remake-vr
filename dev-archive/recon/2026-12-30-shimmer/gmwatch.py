"""gmwatch.py [seconds]: is the play world's game mode there, and is it still a live actor? Four looks a second through the connector; a line
only when something changes, with the seconds since the injector's log began (the crash of SH2-145 keeps a clock counted from there)."""
import datetime, json, os, re, sys, time, urllib.parse
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
LOG = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "log.txt")
t0 = datetime.datetime.strptime(re.match(r"\[([\d\- :.]+)\]", open(LOG, encoding="utf-8", errors="replace").readline()).group(1), "%Y-%m-%d %H:%M:%S.%f").timestamp()
worlds = ue.get("/api/explorer/objects_by_class?limit=200&className=" + urllib.parse.quote("Class /Script/Engine.World")); worlds = worlds.get("results") or worlds.get("objects")
main = next(w["address"] for w in worlds if w["fullName"].endswith("Main.main"))
def f(a, n):
    try: return ue.field(a, n).get("value")
    except Exception as e: return "no answer"
told, end = None, time.time() + float(sys.argv[1] if len(sys.argv) > 1 else 600)
while time.time() < end:
    g = f(main, "AuthorityGameMode"); now = (g or {}).get("fullName", "NONE")[-60:] if not isinstance(g, str) else g
    if isinstance(g, dict): now += "  being destroyed: %s, life span %s" % (f(g["address"], "bActorIsBeingDestroyed"), f(g["address"], "InitialLifeSpan"))
    if now != told: print("%s  %.1f s of log: %s" % (time.strftime("%H:%M:%S"), time.time() - t0, now), flush=True); told = now
    time.sleep(0.25)
