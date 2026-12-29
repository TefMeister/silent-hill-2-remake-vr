"""nosave.py [none|transient] : the nameless pickup gets the engine's RF_Transient flag (UObject +8, bit 0x40) from outside, then ReloadGame: does it come back? Also every field of the pickup class that speaks of saving. [SH2-151 step 7]"""
import ctypes, struct, sys, time, mq, row, trial as t, nameless_find as nf
from ctypes import wintypes as W
import subprocess
def wr(a, data):
    pid = int(subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout.split('","')[1])
    k = ctypes.windll.kernel32; k.OpenProcess.restype = W.HANDLE; h = k.OpenProcess(0x38, False, pid); n = ctypes.c_size_t()
    return bool(k.WriteProcessMemory(W.HANDLE(h), ctypes.c_void_p(a), data, len(data), ctypes.byref(n)))
def trip():
    gi = mq.of("/Script/SHProto.SHGameInstance")[0]["address"]; j = mq.james(); mq.call(gi, "ReloadGame", {"bSaveOnDisk": False, "Title": "x", "GrabScreenShot": False, "Movie": None, "UnskipableLen": 0.0}); t0 = time.time()
    while time.time() - t0 < 40:
        time.sleep(0.5)
        try: n = mq.james()
        except Exception: continue
        if n and n != j and nf.near(): break
    time.sleep(2.5)
for mode in sys.argv[1:]:
    l = nf.near(); print("##", mode, "before:", [(nf.row(a), a) for a in l])
    for a in l:
        if str(nf.row(a)) in ("None", ""):
            f = struct.unpack("<I", row.mem(int(a, 16) + 8, 4))[0]; print("  flags 0x%08X" % f)
            if mode == "transient": print("  written:", wr(int(a, 16) + 8, struct.pack("<I", f | 0x40)), "0x%08X" % struct.unpack("<I", row.mem(int(a, 16) + 8, 4))[0])
            if mode == "bsavegame": import guard_set as g; g.setf(a, "bSaveGame", False)
            if mode == "destroy": mq.call(a, "K2_DestroyActor")
            print("  bSaveGame", mq.field(a, "bSaveGame"))
    trip(); print("  after:", [(nf.row(a), a) for a in nf.near()])
