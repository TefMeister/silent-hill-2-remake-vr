"""scene.py alive|take|kill : the whole scene on the shipped list, in three parts of under a minute each. alive: a save while it sleeps and the gun lies there (slot 5).
take: the med box, the syringe and the gun with Quest A and X while the woken mannequin attacks. kill: shot dead with real bullets, a save (slot 6), a round trip. [SH2-149, SH2-151 step 7]"""
import subprocess, sys, time, mq, trial as t, reload as r, markerprobe as mp
def save(slot, title):
    gs = [a for c, n, a in mq.find("Default__GameBaseStatics", 5)][0]
    mq.call(gs, "MakeFullSave", {"WorldContextObject": mq.james(), "SlotIndex": slot, "Title": title, "GrabScreenShot": False, "AllowAsyncOperation": False}); time.sleep(2); print("saved in slot", slot)
def said(m, words):
    for l in t.since(m, "sh2vr]"):
        if any(w in l for w in words): print("  ", l[:12], l[l.find("sh2vr]") + 7:][:190])
part = sys.argv[1]; m = t.mark()
if part == "alive":
    t.head(-90.0); t.james(-9965.0, 30240.0); time.sleep(1); r.show("asleep"); save(5, "sh2-149 new alive")
elif part == "take":
    print(subprocess.run([sys.executable, "takeall.py"], capture_output=True, text=True).stdout); said(m, ("WOKEN", "TAKEN", "KILLED")); t.head(-90.0); t.james(-9965.0, 30240.0)
elif part == "kill":
    import rounds as ro
    ro.fresh(); ro.shot(); said(m, ("WOKEN", "KILLED")); r.show("dead")
    if not any("KILLED" in l for l in t.since(m)): sys.exit("NOT DEAD: nothing saved")
    print("  marks under the world:", mp.under()); save(6, "sh2-149 new dead"); ro.trip(); ro.watch(5); r.show("after the round trip"); print("  marks:", mp.under())
