"""atpc.py: is someone USING the PC? Only a mouse click or a key press counts, never mouse movement alone
   (Tefa, 2026-12-03: "i might just move the mouse by accident"). The Windows idle clock resets on movement too, so the
   buttons and keys themselves are watched: every virtual key and mouse button, polled by a small thread.

       w = atpc.Watch()      starts watching
       w.pressed()           True when a key or button went down since the last call (and forgets it)
       w.quiet_for()         seconds since the last press seen (a large number when none was seen)
       w.stop()

   Keys this process's own tools send are not seen as presses here as long as they are POSTED to a window
   (PostMessage), which is how the rig sends Enter; SendInput would be seen, so the rig does not use it."""
import ctypes, threading, time

_u = ctypes.windll.user32
_KEYS = [k for k in range(1, 255) if k not in (0x07, 0xFF)]


class Watch:
    def __init__(self, every=0.02):
        self._hit = False; self._last = 0.0; self._run = True; self._every = every
        for k in _KEYS: _u.GetAsyncKeyState(k)          # forget what was pressed before the watch began
        self._t = threading.Thread(target=self._loop, daemon=True); self._t.start()

    def _loop(self):
        while self._run:
            for k in _KEYS:
                if _u.GetAsyncKeyState(k) & 0x8001:      # down now, or went down since the last ask
                    self._hit = True; self._last = time.time(); break
            time.sleep(self._every)

    def pressed(self):
        h = self._hit; self._hit = False; return h

    def quiet_for(self):
        return 1e9 if self._last == 0.0 else time.time() - self._last

    def stop(self): self._run = False


if __name__ == "__main__":
    w = Watch(); print("watching for 10 s: move the mouse (must stay quiet), then click or press a key")
    for i in range(10):
        time.sleep(1); print(i + 1, "pressed" if w.pressed() else "quiet")
