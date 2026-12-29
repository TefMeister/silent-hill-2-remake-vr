"""takegun.py : the gun is looked at: A (VR Bench), then Back past our own button layer when the close-up is up; bag and mod lines after each. [SH2-151]"""
import json, subprocess, sys, time, urllib.request, mq, trial as t
j = mq.james(); bag = mq.field(j, "Items")["address"]
def cnt(r): return mq.call(bag, "GetItemCount", {"ItemDataRowName": r})
def bagged(): return {x["ItemRowName"]: x["Quantity"] for x in mq.field(bag, "CollectedItems")}
def back(): urllib.request.urlopen(urllib.request.Request(mq.B + "input/gamepad", data=json.dumps({"buttons": {"b": True}, "duration": 0.3}).encode(), headers={"Content-Type": "application/json"}), timeout=8)
if __name__ == "__main__":
    print("GetItemCount now: Radio", cnt("Radio"), "Syringe", cnt("Syringe"), "Pistol", cnt("Pistol"), "| the bag itself:", bagged()); m = t.mark()
    subprocess.run([sys.executable, "../../tools/sim/press.py", "a", "0.3"], capture_output=True)
    for i in range(12):
        time.sleep(0.5); ex = mq.field(bag, "ItemExecutive")
        if isinstance(ex, dict): print("close-up up after %.1f s: %s" % (i * 0.5, ex.get("className"))); break
    time.sleep(1.5); back(); time.sleep(3.0)
    print("after: Pistol", cnt("Pistol"), "HandgunAmmo", cnt("HandgunAmmo"), "| the bag:", bagged(), "| close-up:", isinstance(mq.field(bag, "ItemExecutive"), dict))
    for l in t.since(m, "sh2vr]"):
        if any(w in l for w in ("places:", "pressed", "holsters: ")) and "status" not in l: print("   ", l[:300])
