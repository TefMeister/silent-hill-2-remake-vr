"""simshot.py OUT.png: one picture from the OpenXR Simulator itself (the runtime's copy of what the game handed it), so it
works while the game's world is paused (the mod's own eyeshot waits on the game's tick). Request file in, picture out:
screenshot.bmp or screenshot.<capture_id>.bmp in %LOCALAPPDATA%/OpenXR-Simulator. Importable: shoot(path)."""
import glob, json, os, sys, time, uuid
SIM = os.path.join(os.environ.get("LOCALAPPDATA", ""), "OpenXR-Simulator")


def _cmd(path, payload):
    tmp = path + ".tmp"
    with open(tmp, "w") as f: json.dump(payload, f)
    for _ in range(50):
        try: os.replace(tmp, path); return True
        except PermissionError: time.sleep(0.005)
    return False


def request():
    t0 = time.time(); cid = uuid.uuid4().hex
    _cmd(os.path.join(SIM, "screenshot_request.json"), {"timestamp": t0, "eye": "both", "include_ui": True, "capture_id": cid, "requested_by": "sh2-lastframe"})
    return t0, cid


def collect(t0, cid, out, timeout=4.0):
    while time.time() - t0 < timeout:
        cands = [p for p in glob.glob(os.path.join(SIM, "screenshot*.bmp")) + glob.glob(os.path.join(SIM, "screenshot*.png"))
                 if os.path.getmtime(p) >= t0 - 0.05]
        if cands:
            time.sleep(0.15)
            from PIL import Image
            Image.open(max(cands, key=os.path.getmtime)).convert("RGB").save(out)
            return time.time() - t0
        time.sleep(0.01)
    return None


def shoot(out, timeout=4.0):
    t0, cid = request()
    return collect(t0, cid, out, timeout)


if __name__ == "__main__":
    print(shoot(sys.argv[1]))
