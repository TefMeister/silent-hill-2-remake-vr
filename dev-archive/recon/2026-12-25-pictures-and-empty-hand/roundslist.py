"""roundslist.py -- the game's own list of the rounds each stored gun has (SHRangedCmbSubcomp.WeaponsAmmoCounts, a map at
+120: 20 bytes an entry = the row's name 8, the count 4, the map's own links 8), beside the gun in hand (+0xBB4).
Read-only, from outside. 2026-12-25 (rounds loaded by hand are lost in a put-away). Do not run it with --help."""
import ctypes, json, struct, subprocess, urllib.parse, urllib.request
from ctypes import wintypes as W
B = "http://127.0.0.1:8899/api/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=5))


def call(addr, name, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": addr, "methodName": name, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=5)).get("result")


out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq SHProto-Win64-Shipping.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
pid = int(out.splitlines()[0].split('","')[1])
k = ctypes.windll.kernel32; k.OpenProcess.restype = W.HANDLE
h = k.OpenProcess(0x10, False, pid)


def mem(a, n):
    b = ctypes.create_string_buffer(n); g = ctypes.c_size_t()
    if not k.ReadProcessMemory(W.HANDLE(h), ctypes.c_void_p(a), b, n, ctypes.byref(g)): raise OSError("read %x" % a)
    return b.raw


sub = [x for x in get("explorer/objects_by_class", className="/Script/SHProto.SHRangedCmbSubcomp")["results"] if "Default__" not in x["fullName"]][-1]["address"]
data, num, cap = struct.unpack("<Qii", mem(int(sub, 16) + 120, 16))
print("the list: %d entr%s (room for %d)" % (num, "y" if num == 1 else "ies", cap))
for i in range(max(0, min(num, 32))):
    idx, no, n, a, b = struct.unpack("<IIiii", mem(data + i * 20, 20))
    print("  name 0x%X/%d -> %d round(s)" % (idx, no, n))
w = call(sub, "GetEquippedRangedWeapon")
w = w.get("value", w) if isinstance(w, dict) else w
a = w.get("address") if isinstance(w, dict) else None
print("in hand:", (w.get("className") or w.get("name")) if isinstance(w, dict) else w, "| rounds in the gun:", struct.unpack("<i", mem(int(a, 16) + 0xBB4, 4))[0] if a else "-")
