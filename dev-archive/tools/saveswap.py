"""saveswap.py: start an unattended run from a chosen save slot, and put every save back afterwards.

Why: the game's Continue loads the newest slot, and no game function loads a chosen one (KNOWN.md, 2026-11-18). The
newest slot can stand among enemies (James dies within a minute); the prison armory slot is calm and has every weapon.
Done by hand twice (2026-11-18, 2026-11-19), so it is a tool now.

    python saveswap.py start [slot=3]   game CLOSED: copies the whole save folder away, then puts slot N's file over
                                         every other slot (Continue loads slot N's place whichever slot it follows)
    python saveswap.py start here       game CLOSED: copies the save folder away and changes nothing: the run plays from
                                         whatever Continue loads, `end` puts back what it wrote (run-sim.ps1, F-304)
    python saveswap.py end              game CLOSED: puts every file back from the copy and proves it by hash
    python saveswap.py status           says whether a swap is in force

OUR OWN NAMED SAVES (2026-12-10, Tefa: "please create your own save files you know"; slot numbers stopped meaning
what the notes said once Tefa played on, and a run meant for the town start loaded a spot where James was killed):

    python saveswap.py keep <slot> <name> "<where James stands, what is there>"
                                         copies slot N's file into our own library under a name (from the copy
                                         when a swap is in force, so it is always the REAL slot N; a last word
                                         `live` takes the slot file as it is NOW: a save the run itself made)
    python saveswap.py list             every named save with its note, date and hash
    python saveswap.py start <name>     as `start N`, but the named save goes over every slot

The library lives in Saved/sh2vr-named-saves/<name>/ (save.sav + about.json), never in the repo. A name is small
letters, digits and dashes. `keep` never overwrites a name: pick a new one.

The copy lives beside the save folder's parent (Saved/sh2vr-saveswap/), never in the repo. `end` removes files the run
added and restores the ones it changed; it refuses to run twice. Nothing here reads or prints the Steam id.
"""
import glob, hashlib, json, os, shutil, subprocess, sys, time

ROOT = os.path.join(os.environ["LOCALAPPDATA"], "SilentHill2", "Saved")
KEEP = os.path.join(ROOT, "sh2vr-saveswap")
NAMED = os.path.join(ROOT, "sh2vr-named-saves")
MARK = os.path.join(KEEP, "swap.json")
GAME_EXE = "SHProto-Win64-Shipping.exe"


END_WAIT_S = 90   # how long `end` waits for a closing game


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
    # CSV output carries the full name: the table form cuts it to 25 characters ("SHProto-Win64-Shipping.ex"), which made
    # this check miss a running game until 2026-12-20 (a swap ran while the game was still shutting down; no harm, by hash).
    out = subprocess.run(["tasklist", "/FO", "CSV", "/NH", "/FI", "IMAGENAME eq " + GAME_EXE], capture_output=True, text=True).stdout
    return '"%s"' % GAME_EXE.lower() in out.lower()


def named_file(name):
    return os.path.join(NAMED, name, "save.sav")


def keep(slot, name, what, live=False):
    import re
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]*", name):
        sys.exit("saveswap: a name is small letters, digits and dashes")
    if os.path.exists(os.path.join(NAMED, name)):
        sys.exit("saveswap: the name %r is taken; pick a new one" % name)
    d = save_dir()
    if os.path.exists(MARK) and not live:   # a swap is in force: the real slot N is in the copy (`live` = the file this run wrote)
        with open(MARK) as f:
            d = json.load(f)["copy"]
    src = os.path.join(d, "SaveGameData_%d.sav" % slot)
    if not os.path.exists(src):
        sys.exit("saveswap: slot %d has no file" % slot)
    os.makedirs(os.path.join(NAMED, name))
    shutil.copy2(src, named_file(name))
    about = {"name": name, "what": what, "kept": time.strftime("%Y-%m-%d %H:%M"), "from_slot": slot,
             "sha256": sha(named_file(name)), "slot_file_date": time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(src)))}
    with open(os.path.join(NAMED, name, "about.json"), "w", encoding="utf-8") as f:
        json.dump(about, f, indent=1)
    print("saveswap: kept slot %d as %r (%s)" % (slot, name, what))


def listing():
    names = sorted(n for n in (os.listdir(NAMED) if os.path.isdir(NAMED) else []) if os.path.exists(named_file(n)))
    if not names:
        print("saveswap: no named saves yet (keep <slot> <name> \"<what>\")"); return
    for n in names:
        with open(os.path.join(NAMED, n, "about.json"), encoding="utf-8") as f:
            a = json.load(f)
        ok = "ok" if sha(named_file(n)) == a["sha256"] else "CHANGED SINCE KEPT"
        print("%-28s %s  (kept %s from slot %s, file %s)  %s" % (n, a["what"], a["kept"], a["from_slot"], ok, a["sha256"][:10]))


def start(slot, name=None, here=False):
    if os.path.exists(MARK):
        sys.exit("saveswap: a swap is already in force (run `end` first)")
    if game_running():
        sys.exit("saveswap: the game is running; close it first")
    d = save_dir()
    src = named_file(name) if name else os.path.join(d, "SaveGameData_%d.sav" % slot)
    if not here and not os.path.exists(src):
        sys.exit("saveswap: no named save %r (see `list`)" % name if name else "saveswap: slot %d has no file" % slot)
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
    others = [] if here else [x for x in slots if os.path.abspath(x) != os.path.abspath(src)]
    with open(MARK, "w") as f:
        json.dump({"copy": copy, "before": before, "slot": slot, "over": sorted(os.path.basename(x) for x in others)},
                  f, indent=1)
    if here:
        print("saveswap: %d files copied away, nothing changed. Run `end` after the game closes." % len(before))
        return
    data = open(src, "rb").read()
    for x in others:
        with open(x, "wb") as f:
            f.write(data)
    if name:
        print("saveswap: the named save %r now sits in every slot (%d); %d files copied away. Run `end` after the game closes."
              % (name, len(others), len(before)))
        return
    os.utime(src, None)                # and slot N itself is the newest too
    print("saveswap: slot %d now sits in every slot (%d others); %d files copied away. Run `end` after the game closes."
          % (slot, len(others), len(before)))


def end():
    if not os.path.exists(MARK):
        sys.exit("saveswap: no swap in force")
    # 2026-12-25 (F-503, SH2-100): right after the console's quit the game may still write a save: wait until its process is gone
    t0, waited = time.time(), False
    while game_running():
        if time.time() - t0 > END_WAIT_S:
            sys.exit("saveswap: the game is still running after %d s; close it first" % END_WAIT_S)
        if not waited:
            waited = True
            print("saveswap: the game is still closing, waiting for it", flush=True)
        time.sleep(1)
    if waited:
        time.sleep(3)
        print("saveswap: the game is gone after %d s" % (time.time() - t0), flush=True)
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
        slot = 3; name = None; here = False
        for a in sys.argv[2:]:
            if a.startswith("slot="):
                slot = int(a[5:])
            elif a.isdigit():   # 2026-12-03: a bare number was silently ignored and slot 3 loaded instead
                slot = int(a)
            elif a == "here":
                here = True
            elif os.path.exists(named_file(a)):
                name = a
            else:
                sys.exit("saveswap: did not understand %r (use: start slot=N, start N, or start <name> from `list`)" % a)
        start(slot, name, here)
    elif cmd == "keep":
        live = sys.argv[-1] == "live"     # 2026-12-26: a save THIS run made (a swap in force), not the real slot of the copy
        args = sys.argv[:-1] if live else sys.argv
        if len(args) != 5 or not args[2].isdigit():
            sys.exit('saveswap: keep <slot> <name> "<where James stands, what is there>" [live]')
        keep(int(args[2]), args[3], args[4], live)
    elif cmd == "list":
        listing()
    elif cmd == "end":
        end()
    elif cmd == "status":
        print("saveswap: a swap is in force" if os.path.exists(MARK) else "saveswap: no swap in force")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
