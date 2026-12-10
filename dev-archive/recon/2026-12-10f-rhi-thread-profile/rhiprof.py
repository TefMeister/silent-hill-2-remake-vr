"""rhiprof.py: WHAT does one thread of the game spend its time on? (2026-12-10, row SH2-049)

    python rhiprof.py sample <out.json> [--thread RHIThread] [--seconds 20] [--frames 48]
    python rhiprof.py report <out.json> [--top 40]
    python rhiprof.py diff <a.json> <b.json> [--top 25]

`sample` suspends the thread for well under a millisecond per sample (waitstacks.py's walker; no debugger) and keeps
every stack as (module, offset) pairs. `report` prints: the share of samples per module at the LEAF (where the
processor really is), and the INCLUSIVE share per function (a function counts once for every sample it is anywhere on
the stack of), the game's functions found from the exe's own function table (.pdata), so no symbols are needed.
`diff` puts two reports side by side (ms per frame when --frame-ms is given).
"""
import argparse, bisect, collections, ctypes, json, os, struct, sys, time

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "optimiser"))
import waitstacks as ws

EXE = r"C:\Steam\steamapps\common\SILENT HILL 2\SHProto\Binaries\Win64\SHProto-Win64-Shipping.exe"


def sample(a):
    pid = ws.find_pid(a.proc)
    hproc = ws.k32.OpenProcess(ws.PROCESS_ALL, False, pid)
    sym = ws.Symbolizer(hproc)
    target = None
    for tid in ws.list_threads(pid):
        h = ws.k32.OpenThread(ws.THREAD_ALL, False, tid)
        if h and ws.thread_name(h) == a.thread: target = h; break
    if target is None: raise SystemExit("no thread named " + a.thread)
    stacks, names = [], {}
    end = time.perf_counter() + a.seconds
    while time.perf_counter() < end:
        if ws.k32.SuspendThread(target) != 0xFFFFFFFF:
            try: pcs = ws.walk(hproc, target, a.frames)
            finally: ws.k32.ResumeThread(target)
            if pcs:
                st = []
                for pc in pcs:
                    base = ws.dbg.SymGetModuleBase64(hproc, pc)
                    st.append([sym.module(base) if base else "?", pc - base if base else pc])
                    if pc not in names: names[pc] = sym.name(pc)
                stacks.append(st)
        time.sleep(a.interval / 1000)
    # exported names where dbghelp knows one (system DLLs), keyed "module+offset"
    known = {}
    for st in stacks: pass
    json.dump({"thread": a.thread, "seconds": a.seconds, "stacks": stacks}, open(a.out, "w"))
    print("%d samples of %s in %.0f s -> %s" % (len(stacks), a.thread, a.seconds, a.out))


def pdata_starts(path):
    """Sorted function start offsets from the exe's exception directory."""
    with open(path, "rb") as f: d = f.read(0x1000)
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = pe + 24
    exc_rva, exc_size = struct.unpack_from("<II", d, opt + 112 + 3 * 8)
    sec = opt + struct.unpack_from("<H", d, pe + 20)[0]
    off = None
    for i in range(nsec):
        va, vsz, raw_sz, raw = struct.unpack_from("<IIII", d, sec + i * 40 + 8)[1], struct.unpack_from("<I", d, sec + i * 40 + 8)[0], 0, 0
        vsize, vaddr, rsize, rptr = struct.unpack_from("<IIII", d, sec + i * 40 + 8)
        if vaddr <= exc_rva < vaddr + max(vsize, rsize): off = rptr + exc_rva - vaddr
    with open(path, "rb") as f:
        f.seek(off); raw = f.read(exc_size)
    starts = sorted(set(struct.unpack_from("<I", raw, i)[0] for i in range(0, len(raw) - 11, 12)))
    return starts


def load(path, starts):
    data = json.load(open(path))
    leaf_mod, incl, leaf_fn = collections.Counter(), collections.Counter(), collections.Counter()
    n = len(data["stacks"])
    for st in data["stacks"]:
        seen = set()
        for depth, (mod, off) in enumerate(st):
            if mod.lower().startswith("shproto"):
                i = bisect.bisect_right(starts, off) - 1
                key = "game+%#x" % starts[i] if i >= 0 else "game+%#x" % off
            else:
                key = mod if depth else mod   # other modules: one bucket per module
            if depth == 0:
                leaf_mod[mod] += 1
                leaf_fn[key] += 1
            seen.add(key)
        for k in seen: incl[k] += 1
    return n, leaf_mod, leaf_fn, incl


def report(a):
    starts = pdata_starts(EXE)
    n, leaf_mod, leaf_fn, incl = load(a.file, starts)
    f = a.frame_ms / 100.0 if a.frame_ms else None
    def show(c, top):
        for k, v in c.most_common(top):
            pct = 100.0 * v / n
            print("  %5.1f %%%s  %s" % (pct, "  %5.2f ms" % (pct * f) if f else "", k))
    print("%d samples" % n)
    print("-- where the processor is (leaf), by module:"); show(leaf_mod, 14)
    print("-- where the processor is (leaf), by function:"); show(leaf_fn, a.top)
    print("-- inclusive (anywhere on the stack), by function / module:"); show(incl, a.top)


def diff(a):
    starts = pdata_starts(EXE)
    na, _, la, ia = load(a.file, starts)
    nb, _, lb, ib = load(a.file2, starts)
    rows = []
    for k in set(ia) | set(ib):
        pa, pb = 100.0 * ia[k] / na, 100.0 * ib[k] / nb
        rows.append((abs(pa - pb), pa, pb, k))
    rows.sort(reverse=True)
    print("inclusive share, A then B (%d / %d samples):" % (na, nb))
    for _, pa, pb, k in rows[:a.top]: print("  %5.1f %%  %5.1f %%  %+5.1f  %s" % (pa, pb, pb - pa, k))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["sample", "report", "diff"])
    ap.add_argument("file")
    ap.add_argument("file2", nargs="?")
    ap.add_argument("--proc", default="SHProto-Win64-Shipping")
    ap.add_argument("--thread", default="RHIThread")
    ap.add_argument("--seconds", type=float, default=20)
    ap.add_argument("--interval", type=float, default=1.0)
    ap.add_argument("--frames", type=int, default=48)
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--frame-ms", type=float, default=0.0)
    a = ap.parse_args()
    a.out = a.file
    {"sample": sample, "report": report, "diff": diff}[a.cmd](a)
