"""wincap.py: fast pictures of the game's FLAT WINDOW itself (PrintWindow with the full-content flag: works covered,
takes no focus), and the loud green / purple pixel count of each. Tefa's green speckles and purple flashes
(2026-12-10) were in this window; the pretend headset's eye pictures had none.
  wincap.py watch <seconds> <tag>            one stretch as the game is
  wincap.py ways <seconds>                   the game's own way, the worker way, the game's own way
  wincap.py flips <seconds>                  the worker way flipped on / off every 3 s
  wincap.py sizes <seconds>                  inner size flipped 58 <-> 40 every 5 s, the game's own way"""
import ctypes, os, sys, time
from ctypes import wintypes as w
import numpy as np
from PIL import Image
H = os.path.dirname(os.path.abspath(__file__))
u, gdi = ctypes.windll.user32, ctypes.windll.gdi32
u.SetProcessDPIAware()
def find():
    """the game's own window, by its process (a terminal's title can hold the game's name too)"""
    sys.path.insert(0, os.path.join(H, "..", "2026-12-10h-cores-test")); import mem
    want = mem.pid(); out = []
    def cb(h, _):
        p = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p)); n = ctypes.create_unicode_buffer(200); u.GetWindowTextW(h, n, 200)
        if p.value == want and u.IsWindowVisible(h) and n.value.strip(): out.append(h)
        return True
    u.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)(cb), 0)
    return out[0] if out else sys.exit("no game window")
class BMI(ctypes.Structure):
    _fields_ = [("biSize", w.DWORD), ("biWidth", w.LONG), ("biHeight", w.LONG), ("biPlanes", w.WORD), ("biBitCount", w.WORD), ("biCompression", w.DWORD),
                ("biSizeImage", w.DWORD), ("a", w.LONG), ("b", w.LONG), ("c", w.DWORD), ("d", w.DWORD)]
class Cap:
    def __init__(self):
        self.h = find(); r = w.RECT(); u.GetClientRect(self.h, ctypes.byref(r)); self.W, self.Hh = r.right, r.bottom
        self.dc = u.GetDC(self.h); self.mdc = gdi.CreateCompatibleDC(self.dc); self.bmp = gdi.CreateCompatibleBitmap(self.dc, self.W, self.Hh)
        gdi.SelectObject(self.mdc, self.bmp); self.buf = ctypes.create_string_buffer(self.W * self.Hh * 4)
        self.bmi = BMI(ctypes.sizeof(BMI), self.W, -self.Hh, 1, 32, 0, 0, 0, 0, 0, 0)
    def shot(self):
        u.PrintWindow(self.h, self.mdc, 3)   # client only + full content
        gdi.GetDIBits(self.mdc, self.bmp, 0, self.Hh, self.buf, ctypes.byref(self.bmi), 0)
        return np.frombuffer(self.buf, np.uint8).reshape(self.Hh, self.W, 4)[..., 2::-1]
def count(a):
    a = a.astype(np.int16); r, g, b = a[..., 0], a[..., 1], a[..., 2]
    return int(((g > 140) & (r < g * 0.55) & (b < g * 0.55)).sum()), int(((r > 140) & (b > 140) & (g < r * 0.55)).sum())
def stretch(c, secs, tag, each=None):
    t = time.time(); rows = []; worst = 0; last = None; fresh = 0
    while time.time() - t < secs:
        if each: each(time.time() - t)
        a = c.shot(); gn, pu = count(a); rows.append((time.time() - t, gn, pu))
        k = a[::16, ::16].tobytes(); fresh += k != last; last = k
        if gn + pu > worst: worst = gn + pu; Image.fromarray(a.copy()).save(os.path.join(H, "win-%s-worst.png" % tag))
    bad = [(round(x[0], 1), x[1], x[2]) for x in rows if x[1] + x[2] > 20]
    print("%-9s %d pictures (%d different) in %.0f s = %.0f a second, %dx%d; with > 20 loud pixels: %d %s" % (tag, len(rows), fresh, secs, len(rows) / secs, c.W, c.Hh, len(bad), bad[:12]), flush=True)
    return rows
if __name__ == "__main__":
    c = Cap(); secs = float(sys.argv[2])
    if sys.argv[1] == "watch": stretch(c, secs, sys.argv[3])
    else:
        import ab
        if sys.argv[1] == "ways":
            try:
                def one(tag, b):
                    for go in range(3):   # a stretch with the pad box or a pause in it is thrown away and taken again
                        ab.clean(); ab.g.poke(ab.RVA, b); pos = ab.p.log_len(); stretch(c, secs, tag)
                        if not ab.unpause.paused() and not ab.m.box_up() and "menu layer changed" not in ab.p.log_from(pos): return
                        print("  (that stretch had the pad box or a pause in it: again)", flush=True)
                one("inline-1", ab.OLD); one("worker", ab.NEW); one("inline-2", ab.OLD)
            finally: ab.g.poke(ab.RVA, ab.OLD)
            print("paused at the end:", ab.unpause.paused())
        elif sys.argv[1] == "sizes":
            st = {"n": -1}
            def each(t):
                n = int(t // 5)
                if n != st["n"]: st["n"] = n; ab.m.sky.cmd("r.ScreenPercentage %d" % (40 if n % 2 else 58))
            try: ab.clean(); stretch(c, secs, "sizes", each)
            finally: ab.m.sky.cmd("r.ScreenPercentage 58")
        elif sys.argv[1] == "flips":
            st = {"n": -1}
            def each(t):
                n = int(t // 3)
                if n != st["n"]: st["n"] = n; ab.g.poke(ab.RVA, ab.NEW if n % 2 else ab.OLD)
            try: ab.clean(); stretch(c, secs, "flips", each)
            finally: ab.g.poke(ab.RVA, ab.OLD)
        print("at the end: paused %s, pad box %s" % (ab.unpause.paused(), ab.m.box_up()))
