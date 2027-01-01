"""gunload.py <revolver|sawnoff|tommy> [rounds] -- Silent Hill 2, a TESTING AID: fills one of the guns of ours with nobody
there, so its shots can be tested from a save where it is empty (the armory save: the revolver and the tommy gun both said
"click ... is empty", 2027-01-01). It hands the mod's own dev command `<gun> rounds N` (newgun.cpp's command file in the
UEVR profile, read four times a second) and then reads the plugin's log for the command's line.
No number = the gun's full load (revolver 6, sawn-off 4, tommy gun 30). The gun may be in hand or away: the count is kept.
Never part of a shipped default: the file is only ever written by a test. Read this header; do not run it with --help.
[ID SH2-105] 2027-01-01"""
import os, sys, time

PROFILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
LOG, CMD = os.path.join(PROFILE, "log.txt"), os.path.join(PROFILE, "sh2vr_newgun.txt")
FULL = {"revolver": 6, "sawnoff": 4, "tommy": 30}
WAIT_S = 3.0


def main():
    args = sys.argv[1:]
    if not args or args[0] not in FULL:
        print(__doc__); return 2
    gun = args[0]
    n = int(args[1]) if len(args) > 1 else FULL[gun]
    line = "%s rounds %d" % (gun, n)
    size = os.path.getsize(LOG) if os.path.exists(LOG) else 0
    with open(CMD, "w", encoding="ascii") as f:
        f.write(line + "\n")
    t0 = time.time()
    while time.time() - t0 < WAIT_S:
        time.sleep(0.2)
        try:
            with open(LOG, encoding="utf-8", errors="replace") as f:
                f.seek(size)
                if ("command '%s'" % line) in f.read():
                    print("gunload: the game took `%s`" % line)
                    return 0
        except OSError:
            pass
    print("gunload: NO answer to `%s` in the log within %.0f s (is the game in play?)" % (line, WAIT_S))
    return 1


if __name__ == "__main__":
    sys.exit(main())
