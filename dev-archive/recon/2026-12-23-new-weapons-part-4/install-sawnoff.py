"""install-sawnoff.py [dx dy dz]: the stand-in sawn-off's look into the game's profile (the plugin reads it at a draw
when the text changed, and at `sawnoff look`).

Takes sawnoff/sh2vr_newgun_sawnoff_parts.yaw90.txt (the Blender script's set, turned 90 degrees about up because the
game's long guns have the barrel along their mesh's +Y) and SHIFTS every part's pivot by dx dy dz cm in the shotgun
mesh's frame (x = the gun's left, y = forward, z = up). The default shift lays the stand-in's trigger pivot (0, 5.5, 1.3
after the turn) on the game's own trigger bone (0, 1.05, 0.67: `sawnoff sockets`, measured live 2026-12-23), so the hand
that holds the hidden real shotgun holds the stand-in at its trigger."""
import os, shutil, sys
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
shift = [float(v) for v in sys.argv[1:4]] if len(sys.argv) >= 4 else [0.0, 1.05 - 5.5, 0.67 - 1.3]
out = []
for line in open(os.path.join(HERE, "sawnoff", "sh2vr_newgun_sawnoff_parts.yaw90.txt"), encoding="utf-8"):
    w = line.split()
    if w and w[0].split(":")[0] == "mesh":
        w[2:5] = ["%g" % round(float(w[2 + i]) + shift[i], 3) for i in range(3)]
        line = " ".join(w) + "\n"
    out.append(line)
out.insert(0, "# shifted by %g %g %g cm (install-sawnoff.py)\n" % tuple(shift))
os.makedirs(os.path.join(P, "sh2vr_newgun_sawnoff"), exist_ok=True)
src = os.path.join(HERE, "sawnoff", "sh2vr_newgun_sawnoff")
for f in os.listdir(src):
    shutil.copy2(os.path.join(src, f), os.path.join(P, "sh2vr_newgun_sawnoff", f))
open(os.path.join(P, "sh2vr_newgun_sawnoff_parts.txt"), "w", encoding="utf-8", newline="\n").write("".join(out))
print("the sawn-off's look is in the profile: %d part file(s), shift %g %g %g cm" % (len(os.listdir(src)), *shift))
