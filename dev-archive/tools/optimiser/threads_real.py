"""threads_real.py [seconds] [top]: how many ms of processor work each thread of the game does PER FRAME, on the REAL headset.

threads2.ps1 counts frames from the pretend headset's status file; this one counts them from the plugin's own heartbeat
(`sh2vr] alive: frame N`), so it works with any headset. A thread whose work per frame is close to the frame time is the
one holding the frame; when none is, the graphics card or a wait is. Threads are named by Windows' thread description.
Also prints the graphics card's load over the same seconds (nvidia-smi). Reads only.   [ID SH2-155]  2026-12-26
"""
import ctypes, ctypes.wintypes as wt, os, re, subprocess, sys, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import waitstacks as ws

LOG = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "log.txt")
k32 = ws.k32


def cpu_ms(h):
    c, e, k, u = wt.FILETIME(), wt.FILETIME(), wt.FILETIME(), wt.FILETIME()
    if not k32.GetThreadTimes(h, ctypes.byref(c), ctypes.byref(e), ctypes.byref(k), ctypes.byref(u)):
        return None
    f = lambda t: ((t.dwHighDateTime << 32) | t.dwLowDateTime) / 10000.0
    return f(k) + f(u)


def beat():
    """(frame number, ms avg) of the last heartbeat, and the file size it was read at"""
    with open(LOG, "rb") as f:
        f.seek(max(0, os.path.getsize(LOG) - 6000))
        m = re.findall(r"alive: frame (\d+), ([0-9.]+) ms avg, headset (\w+)", f.read().decode("utf-8", "replace"))
    return (int(m[-1][0]), float(m[-1][1]), m[-1][2]) if m else None


def wait_new_beat(old):
    t0 = time.time()
    while time.time() - t0 < 20:
        b = beat()
        if b and (old is None or b[0] != old[0]):
            return b, time.perf_counter()
        time.sleep(0.05)
    raise SystemExit("no heartbeat from the plugin in 20 s")


def main():
    seconds = float(sys.argv[1]) if len(sys.argv) > 1 else 15
    top = int(sys.argv[2]) if len(sys.argv) > 2 else 10
    pid = ws.find_pid("SHProto-Win64-Shipping")
    hs = {}
    for tid in ws.list_threads(pid):
        h = k32.OpenThread(ws.THREAD_ALL, False, tid)
        if h:
            hs[tid] = (h, ws.thread_name(h) or "")
    b0, t0 = wait_new_beat(beat())
    c0 = {tid: cpu_ms(h) for tid, (h, _) in hs.items()}
    smi = subprocess.Popen(["nvidia-smi", "--query-gpu=utilization.gpu,power.draw,clocks.gr", "--format=csv,noheader,nounits",
                            "-lms", "500"], stdout=subprocess.PIPE, text=True)
    time.sleep(seconds)
    b1, t1 = wait_new_beat(beat())
    c1 = {tid: cpu_ms(h) for tid, (h, _) in hs.items()}
    smi.terminate()
    gpu = [l.split(",") for l in smi.stdout.read().strip().splitlines() if l.count(",") == 2]
    frames = b1[0] - b0[0]
    wall = (t1 - t0) * 1000
    print(f"{frames} frames in {wall / 1000:.1f} s = {wall / frames:.2f} ms a frame (heartbeat says {b1[1]:.2f}), headset {b1[2]}")
    if gpu:
        u = [float(g[0]) for g in gpu]; p = [float(g[1]) for g in gpu]
        print(f"graphics card: load {sum(u) / len(u):.0f} % (lowest {min(u):.0f}, highest {max(u):.0f}), {sum(p) / len(p):.0f} W, {len(u)} readings")
    rows = []
    for tid, (h, name) in hs.items():
        if c0.get(tid) is not None and c1.get(tid) is not None:
            rows.append(((c1[tid] - c0[tid]) / frames, (c1[tid] - c0[tid]) / wall * 100, name, tid))
    rows.sort(reverse=True)
    print(" ms/frame  busy %  thread")
    for ms, pct, name, tid in rows[:top]:
        print(f"  {ms:6.2f}  {pct:5.1f}   {name or '(no name)'} [{tid}]")
    print(f"all threads together: {sum(r[0] for r in rows):.1f} ms of work a frame")


if __name__ == "__main__":
    main()
