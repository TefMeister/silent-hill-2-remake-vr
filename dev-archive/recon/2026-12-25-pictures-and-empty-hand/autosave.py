"""autosave.py [look] -- asks the game for its own automatic save now (SHGameplayStatics.CreateAutoSave) and says what the newest save
file holds about the weapon in the hand (SH2-127, 2026-12-25). `look` = only the newest file. Under saveswap only. No --help."""
import glob, json, os, re, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=8))


def call(a, n, args):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args}).encode(), headers={"Content-Type": "application/json"})
    try: return json.load(urllib.request.urlopen(r, timeout=8)).get("result")
    except urllib.error.HTTPError as e: return "REFUSED " + e.read().decode()[:300]


folder = [d for d in glob.glob(os.path.expandvars(r"%LOCALAPPDATA%\SilentHill2\Saved\SaveGames\*")) if os.path.isdir(d)][0]
newest = lambda: max(glob.glob(folder + r"\*.sav"), key=os.path.getmtime)
if sys.argv[1:] != ["look"]:
    gs = get("explorer/search", query="Default__SHGameplayStatics", limit=3)["results"][0]["address"]
    print("asked:", call(gs, "CreateAutoSave", {"WorldContextObject": get("player")["pawn"]["address"]})); time.sleep(4)
f = max((x for x in glob.glob(folder + r"\*.sav") if "SaveGameData" in os.path.basename(x)), key=os.path.getmtime); s = open(f, "rb").read()
print(os.path.basename(f), time.strftime("%H:%M:%S", time.localtime(os.path.getmtime(f))), len(s), "bytes; NoWeapon in it:", s.count(b"NoWeapon"))
for m in re.finditer(rb"[A-Za-z]*(Equip|WeaponsAmmo|CurrentWeapon|HeldWeapon)[A-Za-z]*", s):
    print("  ", m.group(0).decode(), "->", b" ".join(re.findall(rb"[\x20-\x7e]{4,}", s[m.end():m.end() + 160])).decode()[:120])
