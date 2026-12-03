"""unpause.py: if the game is paused (the 'controller disconnected' box, the pause menu), hide it and go back to play. Says what it did.
   Never presses Enter when the game is NOT paused: in play Enter itself pauses."""
import ue, time
def menu():
    d = ue.get("/api/explorer/search?query=InGameMenuWidget_BP_C%20/Engine/Transient&limit=5")
    return [r["address"] for r in d["results"] if r["className"] == "InGameMenuWidget_BP_C"]
gs = ue.get("/api/explorer/search?query=Default__GameplayStatics&limit=1")["results"][0]["address"]
def paused(): return bool(ue.call(gs, "IsGamePaused", {"WorldContextObject": ue.pawn()}).get("result"))
if __name__ == "__main__":
    if not paused(): print("not paused")
    else:
        for k in range(3):
            m = menu()
            if not m: ue.post("/api/input/key", {"key": "enter", "eventType": "tap"}); time.sleep(1.0); m = menu()
            for a in m: ue.call(a, "ReturnToGame")
            time.sleep(0.8)
            if not paused(): break
        if paused(): ue.call(gs, "SetGamePaused", {"WorldContextObject": ue.pawn(), "bPaused": False}); time.sleep(0.5)   # the last resort: the engine's own switch
        print("was paused; paused now:", paused())
