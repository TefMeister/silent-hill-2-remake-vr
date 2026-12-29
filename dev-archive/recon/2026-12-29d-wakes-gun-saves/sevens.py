"""sevens.py : the placed pistol comes with 7 [SH2-151]. The mannequin off the list. Taken with A, drawn (7), put away and drawn (7), a ReloadGame round trip before the
first shot and drawn (7), one shot (6), emptied, a round trip, drawn (stays 0). Every answer is the mod's own `ammo:` lines. About a minute."""
import subprocess, sys, time, mq, trial as t, rounds as ro
def robot(lines, name):
    open("_step.txt", "w").write("# step\n" + lines + "\n"); t.raw_head(0.0); m = t.mark()
    subprocess.run([sys.executable, "../../tools/sim/robot.py", "_step.txt"], stdout=subprocess.DEVNULL); time.sleep(0.4)
    print("==", name)
    for l in t.since(m, " ammo: "): print("    ", l[l.find("ammo:"):][:170] if "ammo:" in l else l[:170])
HIP = "0.6 R=0.20,1.35,-0.10 L=-0.20,1.20,-0.25\n0.15 rg say=grip\n1.2\n"; AIM = "0.6 R=0.15,1.25,-0.35 L=-0.20,1.20,-0.25 say=aim\n"
def trip():
    gi = mq.of("/Script/SHProto.SHGameInstance")[0]["address"]; j = mq.james(); t0 = time.time()
    mq.call(gi, "ReloadGame", {"bSaveOnDisk": False, "Title": "sevens", "GrabScreenShot": False, "Movie": None})
    while time.time() - t0 < 60:
        time.sleep(0.4)
        try:
            if mq.james() not in (None, j): break
        except Exception: pass
    time.sleep(5.0); print("== a round trip, %.0f s; owns" % (time.time() - t0), own())
def own():
    bag = mq.field(mq.james(), "Items")["address"]; return {r: mq.call(bag, "GetItemCount", {"ItemDataRowName": r}) for r in ("Pistol", "HandgunAmmo")}
if __name__ == "__main__":
    t.head(-90.0); t.james(-9965.0, 30240.0); print("list:", t.lists(enemy=False)); t.cmd("reset"); time.sleep(3.5)
    m = t.mark(); print(subprocess.run([sys.executable, "takeall.py"], capture_output=True, text=True).stdout[-900:])
    print("owns", own()); t.head(-90.0); t.james(-9965.0, 30240.0)
    robot(HIP, "first draw"); robot(HIP, "put away"); robot(HIP, "second draw, no shot between"); robot(HIP, "put away")
    trip(); robot(HIP, "drawn after a save and load, never fired")
    robot(AIM + "0.12 rt say=shot\n0.8\n", "one shot"); robot(AIM + "0.12 rt\n0.6\n" * 7, "the rest")
    robot(HIP, "put away"); trip(); robot(HIP, "drawn after a save and load, fired empty")
    print("owns", own()); t.lists()
