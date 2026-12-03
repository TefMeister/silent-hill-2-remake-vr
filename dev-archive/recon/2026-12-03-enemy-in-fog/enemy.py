"""enemy.py: one Lying Figure from the game's own spawner, woken and put at a spot. Prints its address.
   enemy.py new x y z   (the spawner gives one figure; a second call reuses it)
   Needs: the game in play and NOT paused (unpause.py), god mode on for an unattended run
   (the pawn's Health component, SHDebug_Character_Health_GodMode: a toggle)."""
import sys, time, json, ue
def spawner():
    d = ue.get("/api/explorer/search?query=LyingFigure_SP_FW_C_0&limit=5")
    for r in d["results"]:
        if r["className"] == "LyingFigure_SP_FW_C": return r["address"]
def new(x, y, z):
    s = spawner()
    old = (ue.call(s, "GetSpawnedActor").get("result") or {}).get("address")
    if not old:          # Despawn does not remove it and Spawn makes no second one: the first is reused
        ue.call(s, "Spawn"); time.sleep(0.3)
    e = ue.call(s, "GetSpawnedActor")["result"]["address"]
    c = ue.call(e, "GetController")["result"]["address"]
    ue.call(e, "SetActorHiddenInGame", {"bNewHidden": False}); ue.call(e, "SetActorTickEnabled", {"bEnabled": True})
    ue.call(e, "SetActorEnableCollision", {"bNewActorEnableCollision": True})
    ue.setloc(e, x, y, z)
    ue.call(e, "EnableActor", {}); ue.call(c, "EnableBehaviorTree")
    return e, c
if __name__ == "__main__":
    e, c = new(*[float(v) for v in sys.argv[2:5]])
    print(e, c)
