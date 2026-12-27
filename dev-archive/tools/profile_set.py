"""profile_set.py [show | Name=N ...]     [ID SH2-170]  2026-12-27
The game's own menu settings (PlayerProfile.sav, GFXSettings: a list of names, each followed by a whole number), read
or changed with the game CLOSED: Adv_ShadowQuality, Adv_TextureQuality, Adv_EffectsQuality, Adv_ShadersQuality,
Adv_LensFlares, Adv_ImageSharpening, Adv_DLSSQuality (2 = Balanced, inner size 58 %), Adv_Supersampling (4 = DLSS) ...
The file's length never changes (four bytes swapped per setting). A dated copy is kept beside "D:/SH2 builds" first.
`restore` puts the newest copies back. The game's levels are its menu's, not the engine's `sg.` groups.
2026-12-27 11:45: THE GAME TAKES THESE FROM GameUserSettings.ini (its GFXSettings line, the same names), and writes the
profile from that: a change in the profile alone is ignored and overwritten at the start (two runs "on Low" and one "on
High" were plain Medium; 0 console variables differed). So both files are changed, the ini being the one that counts."""
import glob, os, re, shutil, struct, subprocess, sys, time

D = glob.glob(os.path.join(os.environ["LOCALAPPDATA"], "SilentHill2", "Saved", "SaveGames", "*", "PlayerProfile.sav"))[0]
KEEP = "D:/SH2 builds/profile-copies"
INI = glob.glob(os.path.join(os.environ["LOCALAPPDATA"], "SilentHill2", "Saved", "Config", "Windows*", "GameUserSettings.ini"))[0]


def fields(b):
    out, i = {}, b.find(b"Adv_Quality\x00")
    for name in (b"VSync", b"FpsCap", b"Raytracing", b"DynamicRes", b"FrameGen", b"Panini"):
        pass
    i = 0
    while True:
        i = b.find(b"Adv_", i)
        if i < 0: break
        e = b.find(b"\x00", i)
        name = b[i:e].decode()
        if name != "Adv_Quality" and name.isidentifier() and len(b) >= e + 5 and name not in out:
            out[name] = (e + 1, struct.unpack_from("<i", b, e + 1)[0])
        i = e + 1
    return out


def main():
    if subprocess.run("tasklist", capture_output=True, text=True).stdout.lower().count("shproto-win64-shipping"):
        if sys.argv[1:] != ["show"]: raise SystemExit("the game is running: close it first")
    b = bytearray(open(D, "rb").read())
    f = fields(bytes(b))
    a = sys.argv[1:]
    if not a or a == ["show"]:
        ini = dict(re.findall(r'\("(Adv_\w+)", (-?\d+)\)', open(INI, encoding="utf-8", errors="replace").read()))
        for k, (_, v) in f.items(): print("%-28s profile %d   ini %s" % (k, v, ini.get(k, "-")))
        return
    os.makedirs(KEEP, exist_ok=True)
    if a == ["restore"]:
        newest = max(glob.glob(os.path.join(KEEP, "PlayerProfile-*.sav")), key=os.path.getmtime)
        shutil.copy2(newest, D); print("put back", os.path.basename(newest))
        newest = max(glob.glob(os.path.join(KEEP, "GameUserSettings-*.ini")), key=os.path.getmtime)
        shutil.copy2(newest, INI); print("put back", os.path.basename(newest)); return
    shutil.copy2(D, os.path.join(KEEP, "PlayerProfile-%s.sav" % time.strftime("%Y-%m-%d-%H%M%S")))
    shutil.copy2(INI, os.path.join(KEEP, "GameUserSettings-%s.ini" % time.strftime("%Y-%m-%d-%H%M%S")))
    ini = open(INI, encoding="utf-8", errors="replace", newline="").read()
    for spec in a:
        k, v = spec.split("=")
        if k not in f: raise SystemExit("no such setting: " + k)
        struct.pack_into("<i", b, f[k][0], int(v)); print("%s %d -> %s" % (k, f[k][1], v))
        ini, n = re.subn(r'\("%s", -?\d+\)' % k, '("%s", %d)' % (k, int(v)), ini)
        if n != 1: raise SystemExit("the ini has %d lines for %s" % (n, k))
    open(D, "wb").write(b)
    open(INI, "w", encoding="utf-8", newline="").write(ini)


if __name__ == "__main__":
    main()
