"""marks.py : a different mark into each plain field of our spawner, read back; then the game's own full save into <slot>. [SH2-149 step 7]
   marks.py <slot> <title>"""
import json, sys, time, urllib.request, mq, spawner
def setf(a, n, v):
    r = urllib.request.Request(mq.B + "explorer/field", data=json.dumps({"address": a, "fieldName": n, "value": v}).encode(), headers={"Content-Type": "application/json"})
    try: return json.load(urllib.request.urlopen(r, timeout=8)).get("success", "ok")
    except Exception as e: return "ERR %s" % e
sp = spawner.ours(); re_ = mq.field(sp, "MaiReincarnation")["address"]
for a, n, v in ((sp, "AutoRespawnDelay", 77.5), (sp, "LookAtActorRange", 123.0), (sp, "LookAtActorPriority", 3), (sp, "LookAtComponentTag", "PL-001-killed"), (sp, "_UniqueTag", "PL-001-killed"),
                (sp, "MonsterLethargic", True), (sp, "Spawn Death Type", 2), (sp, "_LastGroundName", "PL-001-killed"), (sp, "bUseCustomWeaponClass", True), (re_, "_ReviveCounter", 7), (re_, "_EnterCounter", 7), (re_, "_OverridenMaxNumber", 7)):
    print(n, "set:", setf(a, n, v), "-> reads", mq.field(a, n))
gs = [a for c, f, a in mq.find("Default__GameBaseStatics", 5)][0]
print("save:", mq.call(gs, "MakeFullSave", {"WorldContextObject": mq.james(), "SlotIndex": int(sys.argv[1]), "Title": sys.argv[2], "GrabScreenShot": False, "AllowAsyncOperation": False}))
