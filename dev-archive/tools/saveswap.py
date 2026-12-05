"""saveswap.py: start an unattended run from a chosen save slot, and put every save back afterwards.

Why: the game's Continue loads the newest slot, and no game function loads a chosen one (KNOWN.md, 2026-11-18). The
newest slot can stand among enemies (James dies within a minute); the prison armory slot is calm and has every weapon.
Done by hand twice (2026-11-18, 2026-11-19), so it is a tool now.

    python saveswap.py start [slot=3]   game CLOSED: copies the whole save folder away, then puts slot N's file over
                                         every other slot (Continue loads slot N's place whichever slot it follows)
    python saveswap.py end              game CLOSED: puts every file back from the copy and proves it by hash
    python saveswap.py status           says whether a swap is in force

The copy lives beside the save folder's parent (Saved/sh2vr-saveswap/), never in the repo. `end` removes files the run
added and restores the ones it changed; it refuses to run twice. Nothing here reads or prints the Steam id.
"""
import glob, hashlib, json, os, shutil, subprocess, sys, time

ROOT = os.path.join(os.environ["LOCALAPPDATA"], "SilentHill2", "Saved")
KEEP = os.path.join(ROOT, "sh2vr-saveswap")
MARK = os.path.join(KEEP, "swap.json")
GAME_EXE = "SHProto-Win64-Shipping.exe"


def save_dir():
    dirs = [d for d in glob.glob(os.path.join(ROOT, "SaveGames", "*")) if os.path.isdir(d) and glob.glob(os.path.join(d, "SaveGameData_*.sav"))]
    if len(dirs) != 1:
        sys.exit("saveswap: expected one save folder with slots, found %d" % len(dirs))
    return dirs[0]


def sha(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def hashes(d):
    return {n: sha(os.path.join(d, n)) for n in sorted(os.listdir(d)) if os.path.isfile(os.path.join(d, n))}


def game_running():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + GAME_EXE], capture_output=True, text=True).stdout
    return GAME_EXE.lower() in out.lower()


def start(slot):
    if os.path.exists(MARK):
        sys.exit("saveswap: a swap is already in force (run `end` first)")
    if game_running():
        sys.exit("saveswap: the game is running; close it first")
    d = save_dir()
    src = os.path.join(d, "SaveGameData_%d.sav" % slot)
    if not os.path.exists(src):
        sys.exit("saveswap: slot %d has no file" % slot)
    slots = glob.glob(os.path.join(d, "SaveGameData_*.sav"))
    newest = max(slots, key=os.path.getmtime)
    copy = os.path.join(KEEP, "saves-" + time.strftime("%Y%m%d-%H%M%S"))
    os.makedirs(KEEP, exist_ok=True)
    shutil.copytree(d, copy)
    before = hashes(d)
    if hashes(copy) != before:
        sys.exit("saveswap: the copy does not match the save folder; nothing changed")
    # 2026-12-05: Continue follows the slot the game LAST USED, not the newest file (Tefa had loaded the prison the night
    # before, so the town save over the newest slot was never loaded, twice). Slot N now goes over EVERY slot: whichever
    # the game takes, it is N. `end` puts every one back from the copy, checked by hash.
    others = [x for x in slots if os.path.abspath(x) != os.path.abspath(src)]
    with open(MARK, "w") as f:
        json.dump({"copy": copy, "before": before, "slot": slot, "over": sorted(os.path.basename(x) for x in others)},
                  f, indent=1)
    data = open(src, "rb").read()
    for x in others:
        with open(x, "wb") as f:
            f.write(data)
    os.utime(src, None)                # and slot N itself is the newest too
    print("saveswap: slot %d now sits in every slot (%d others); %d files copied away. Run `end` after the game closes."
          % (slot, len(others), len(before)))


def end():
    if not os.path.exists(MARK):
        sys.exit("saveswap: no swap in force")
    if game_running():
        sys.exit("saveswap: the game is running; close it first")
    with open(MARK) as f:
        m = json.load(f)
    d = save_dir()
    for n in os.listdir(d):
        p = os.path.join(d, n)
        if os.path.isfile(p) and n not in m["before"]:
            os.remove(p)
    for n in m["before"]:
        shutil.copy2(os.path.join(m["copy"], n), os.path.join(d, n))
    after = hashes(d)
    if after != m["before"]:
        bad = [n for n in m["before"] if after.get(n) != m["before"][n]]
        sys.exit("saveswap: NOT the same after putting back: %s (the copy is kept)" % ", ".join(bad))
    os.remove(MARK)
    print("saveswap: every save put back, %d files the same by hash (the copy is kept)" % len(after))


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "status"
    if cmd == "start":
        slot = 3
        for a in sys.argv[2:]:
            if a.startswith("slot="):
                slot = int(a[5:])
            elif a.isdigit():   # 2026-12-03: a bare number was silently ignored and slot 3 loaded instead
                slot = int(a)
            else:
                sys.exit("saveswap: did not understand %r (use: start slot=N or start N)" % a)
        start(slot)
    elif cmd == "end":
        end()
    elif cmd == "status":
        print("saveswap: a swap is in force" if os.path.exists(MARK) else "saveswap: no swap in force")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
