"""gunname.py read | lend | clear | watch <s> -- the name of the weapon in hand, which the game keeps at +0x328 of the weapon (an FName, 8 bytes;
the dodge looks its table up by it, SH2-127, 2026-12-25: a gun of ours has none and the dodge crashes the game at +2A99A7B).
  nowep  a gun of ours gets the empty hand's own name, "NoWeapon" (exe+8058A50)
  read   the held weapon, its name by the game's own function and the 8 bytes      lend   a gun of ours gets the name "Pistol"
  clear  the name taken away again      watch <s>   the input mode (15 = dodge) and the name, for that long
Test runs only. Do not run it with --help."""
import ctypes, json, struct, subprocess, sys, time, urllib.parse, urllib.request
from ctypes import wintypes as W
B, AT, PISTOL = "http://127.0.0.1:8899/api/", 0x328, "/Game/Game/Gameplay/Weapons/Pistol/WeaponPistol_BP.WeaponPistol_BP_C"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=5))


def call(addr, name, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": addr, "methodName": name, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=5)).get("result")


out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
k = ctypes.windll.kernel32; k.OpenProcess.restype = W.HANDLE
h = k.OpenProcess(0x38, False, int(out.splitlines()[0].split('","')[1]))


def mem(a, n):
    b = ctypes.create_string_buffer(n); g = ctypes.c_size_t()
    if not k.ReadProcessMemory(W.HANDLE(h), ctypes.c_void_p(a), b, n, ctypes.byref(g)): raise OSError("read %x" % a)
    return b.raw


def put(a, raw):
    g = ctypes.c_size_t()
    if not k.WriteProcessMemory(W.HANDLE(h), ctypes.c_void_p(a), raw, len(raw), ctypes.byref(g)): raise OSError("write %x" % a)


def last(cls): return [x for x in get("explorer/objects_by_class", className=cls)["results"] if "Default__" not in x["fullName"]][-1]["address"]


wm = last("/Script/SHProto.SHWeaponManageCmbSubcomp")
held = lambda: (get("explorer/field", address=wm, fieldName="EquippedWeapon")["value"] or {}).get("address")
g = held(); w = sys.argv[1]
if w in ("lend", "clear", "nowep"):
    if w == "nowep":
        ps = ctypes.WinDLL("psapi"); mods = (ctypes.c_void_p * 4)(); need = W.DWORD(); h2 = k.OpenProcess(0x410, False, int(out.splitlines()[0].split('","')[1]))
        ps.EnumProcessModules(W.HANDLE(h2), mods, ctypes.sizeof(mods), ctypes.byref(need)); raw = mem(mods[0] + 0x8058A50, 8)
    elif w == "lend":
        # any living pistol of the game's lends its name: found in the mod's own log line ("the game's: ... | row Pistol"), read by address
        raw = None
        cls = "BlueprintGeneratedClass " + PISTOL
        for x in get("explorer/objects_by_class", className=cls).get("results", []):
            if "Default__" not in x["fullName"] and x["address"] != g and call(x["address"], "GetItemDataRowName") == "Pistol": raw = mem(int(x["address"], 16) + AT, 8)
        if raw is None: sys.exit("no pistol of the game's to copy the name from")
    else:
        raw = bytes(8)
    put(int(g, 16) + AT, raw)
if w == "watch":
    t = time.time(); co = get("explorer/field", address=get("player")["pawn"]["address"], fieldName="Combat")["value"]["address"]; seen = []
    while time.time() - t < float(sys.argv[2]):
        s = (call(co, "GetCombatInputMode"), call(wm, "GetEquippedWeaponName"))
        if not seen or seen[-1][1] != s: seen.append((round(time.time() - t, 2), s))
    print(seen)
print("held", g, "name", g and call(g, "GetItemDataRowName"), "bytes", g and mem(int(g, 16) + AT, 8).hex(), "| the manager says", call(wm, "GetEquippedWeaponName"))
