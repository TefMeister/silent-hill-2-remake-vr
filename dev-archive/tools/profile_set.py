"""profile_set.py [show | Name=N ...]     [ID SH2-170]  2026-12-27
The game's own menu settings (PlayerProfile.sav, GFXSettings: a list of names, each followed by a whole number), read
or changed with the game CLOSED: Adv_ShadowQuality, Adv_TextureQuality, Adv_EffectsQuality, Adv_ShadersQuality,
Adv_LensFlares, Adv_ImageSharpening, Adv_DLSSQuality (2 = Balanced, inner size 58 %), Adv_Supersampling (4 = DLSS) ...
The file's length never changes (four bytes swapped per setting). A dated copy is kept beside "D:/SH2 builds" first.
`restore` puts the newest copy back. The game's levels are its menu's, not the engine's `sg.` groups."""
import glob, os, shutil, struct, subprocess, sys, time

D = glob.glob(os.path.join(os.environ["LOCALAPPDATA"], "SilentHill2", "Saved", "SaveGames", "*", "PlayerProfile.sav"))[0]
KEEP = "D:/SH2 builds/profile-copies"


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
        for k, (_, v) in f.items(): print("%-28s %d" % (k, v))
        return
    os.makedirs(KEEP, exist_ok=True)
    if a == ["restore"]:
        newest = max(glob.glob(os.path.join(KEEP, "PlayerProfile-*.sav")), key=os.path.getmtime)
        shutil.copy2(newest, D); print("put back", os.path.basename(newest)); return
    shutil.copy2(D, os.path.join(KEEP, "PlayerProfile-%s.sav" % time.strftime("%Y-%m-%d-%H%M%S")))
    for spec in a:
        k, v = spec.split("=")
        if k not in f: raise SystemExit("no such setting: " + k)
        struct.pack_into("<i", b, f[k][0], int(v)); print("%s %d -> %s" % (k, f[k][1], v))
    open(D, "wb").write(b)


if __name__ == "__main__":
    main()
