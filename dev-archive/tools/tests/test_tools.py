"""test_tools.py: eyeshot.py, saveswap.py and optimiser/cvar_ab.py without a game (2026-12-25, F-604 / F-304).

    python dev-archive/tools/tests/test_tools.py

Everything happens in a throwaway folder: APPDATA and LOCALAPPDATA point there before a tool is loaded, so neither the real
profile nor the real saves are ever touched."""
import os, subprocess, sys, tempfile, threading, time, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
BOX = tempfile.TemporaryDirectory(prefix="sh2-tools-test-")
os.environ["APPDATA"] = os.path.join(BOX.name, "roaming")
os.environ["LOCALAPPDATA"] = os.path.join(BOX.name, "local")
PROFILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
SAVES = os.path.join(os.environ["LOCALAPPDATA"], "SilentHill2", "Saved", "SaveGames", "1")
os.makedirs(PROFILE); os.makedirs(SAVES)
sys.path[:0] = [TOOLS, os.path.join(TOOLS, "optimiser")]
import cvar_ab, eyeshot   # noqa: E402  (after the folders are swapped)

GREY = (40, 42, 44)


def picture(left, right):
    from PIL import Image
    im = Image.new("RGB", (640, 340), GREY)
    for x0, kind in ((0, left), (320, right)):
        for bx in range(0, 320, 20):
            for by in range(0, 340, 20):
                c = GREY if kind == "good" else (6, 6, 6) if kind == "dark" else [(250, 20, 20), (20, 250, 20), (30, 30, 250)][(bx + by) // 20 % 3]
                im.paste(c, (x0 + bx, by, x0 + bx + 20, by + 20))
    im.save(eyeshot.BMP)


class Eyes(unittest.TestCase):
    def shots(self, *pairs):
        """judged() with the plugin played by us: each ask answers with the next picture"""
        left = list(pairs)
        def take(gain=1.0, timeout=8.0):
            if not left: return False
            picture(*left.pop(0)); return True
        real, eyeshot.take = eyeshot.take, take
        try: return eyeshot.judged(wait=0)
        finally: eyeshot.take = real

    def test_verdicts(self):
        for pair, want in ((("good", "good"), "clean"), (("good", "blocks"), "MESS"), (("blocks", "good"), "MESS LEFT"), (("good", "dark"), "UNEVEN"), (("dark", "good"), "UNEVEN"), (("blocks", "blocks"), "unclear")):
            picture(*pair); self.assertEqual(eyeshot.verdict(eyeshot.numbers()), want, pair)

    def test_clean_is_one_picture(self):
        self.assertEqual(self.shots(("good", "good"), ("blocks", "good"))[::2], ("clean", ["clean"]))

    def test_a_work_picture_once(self):   # F-604 itself
        self.assertEqual(self.shots(("blocks", "good"), ("good", "good"))[::2], ("clean", ["MESS LEFT", "clean"]))

    def test_a_real_mess_stays(self):
        self.assertEqual(self.shots(*[("good", "blocks")] * 3)[::2], ("MESS", ["MESS"] * 3))

    def test_never_the_same(self):
        self.assertEqual(self.shots(("blocks", "good"), ("good", "blocks"), ("good", "dark"))[0], "NOT THE SAME TWICE")

    def test_no_picture(self):
        self.assertIsNone(self.shots())


class Cvars(unittest.TestCase):
    OWN = b"# Tefa: DLSS on only\r\nr.A 0\r\nr.B 2"   # no line end at the end, on purpose

    def run_ab(self, own, spec, broken=False):
        """main() with the plugin played by a thread: it reads the file when it changes and logs as devcvars.cpp does"""
        for p in (cvar_ab.FILE, cvar_ab.LOG):
            if os.path.exists(p): os.remove(p)
        open(cvar_ab.LOG, "w").close()
        values, seen, stop = {"r.A": "0", "r.B": "2", "r.C": "7"}, [None], threading.Event()
        if own is not None:
            with open(cvar_ab.FILE, "wb") as f: f.write(own)
        def look():
            try: text = open(cvar_ab.FILE, "rb").read()
            except OSError: return
            if text == seen[0]: return
            seen[0] = text
            with open(cvar_ab.LOG, "a") as log:
                for line in text.decode().splitlines():
                    line = line.split("#")[0].split()
                    if len(line) != 2: continue
                    if line[0] not in values: log.write("devcvars: %s is not in this build\n" % line[0]); continue
                    log.write("devcvars: %s %s -> %s\n" % (line[0], values[line[0]], line[1])); values[line[0]] = line[1]
                log.write("devcvars: file read, 1 applied, 0 not found\n")
        def plugin():
            while not stop.is_set(): look(); time.sleep(0.02)
        look()
        t = threading.Thread(target=plugin); t.start()
        during = []
        def frame_ms():
            during.append(dict(values))
            if broken and len(during) == 2: raise KeyboardInterrupt
            return 10.0
        real, cvar_ab.frame_ms = cvar_ab.frame_ms, frame_ms
        argv, sys.argv = sys.argv, ["cvar_ab.py", spec]
        try: cvar_ab.main()
        except KeyboardInterrupt: self.assertTrue(broken)
        finally:
            cvar_ab.frame_ms, sys.argv = real, argv
            time.sleep(0.1); stop.set(); t.join()
        left = open(cvar_ab.FILE, "rb").read() if os.path.exists(cvar_ab.FILE) else None
        return during, values, left

    def test_the_files_own_lines_stay(self):
        during, after, left = self.run_ab(self.OWN, "x: r.B=5 r.C=9")
        self.assertEqual([d["r.B"] for d in during], ["2", "5", "2"]); self.assertEqual([d["r.C"] for d in during], ["7", "9", "7"])
        self.assertEqual(after, {"r.A": "0", "r.B": "2", "r.C": "7"}); self.assertEqual(left, self.OWN)

    def test_no_file_before_none_after(self):
        during, after, left = self.run_ab(None, "x: r.C=9")
        self.assertEqual([d["r.C"] for d in during], ["7", "9", "7"]); self.assertIsNone(left)

    def test_broken_off(self):
        self.assertEqual(self.run_ab(self.OWN, "x: r.B=5", broken=True)[2], self.OWN)


class Saves(unittest.TestCase):
    def tool(self, *words):
        r = subprocess.run([sys.executable, os.path.join(TOOLS, "saveswap.py"), *words], capture_output=True, text=True)
        return r.returncode, r.stdout + r.stderr

    @unittest.skipIf("shproto-win64-shipping.exe" in subprocess.run(["tasklist"], capture_output=True, text=True).stdout.lower(), "the game is running")
    def test_start_here(self):
        files = {"SaveGameData_1.sav": b"one", "SaveGameData_3.sav": b"three", "PlayerProfile.sav": b"profile"}
        def put():
            for n, b in files.items():
                with open(os.path.join(SAVES, n), "wb") as f: f.write(b)
        def there():
            out = {}
            for n in os.listdir(SAVES):
                with open(os.path.join(SAVES, n), "rb") as f: out[n] = f.read()
            return out
        put()
        code, said = self.tool("start", "here"); self.assertEqual(code, 0, said); self.assertEqual(there(), files)
        self.assertIn("a swap is in force", self.tool("status")[1])
        self.assertNotEqual(self.tool("start", "here")[0], 0)   # twice: refused, the first copy stands
        with open(os.path.join(SAVES, "PlayerProfile.sav"), "wb") as f: f.write(b"written by the run")
        with open(os.path.join(SAVES, "SaveGameData_4.sav"), "wb") as f: f.write(b"an autosave")
        code, said = self.tool("end"); self.assertEqual(code, 0, said); self.assertEqual(there(), files)
        time.sleep(1.1)   # the copies are named by the second
        code, said = self.tool("start", "3"); self.assertEqual(code, 0, said); self.assertEqual(there()["SaveGameData_1.sav"], b"three")   # the old way still works
        self.assertEqual(self.tool("end")[0], 0); self.assertEqual(there(), files)


if __name__ == "__main__":
    unittest.main(verbosity=1)
