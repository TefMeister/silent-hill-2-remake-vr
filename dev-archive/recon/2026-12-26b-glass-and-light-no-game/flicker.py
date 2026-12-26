"""flicker.py <clip> <w:h:x:y> [<w:h:x:y> ...]   brightness of picture areas, frame by frame (ffmpeg's crop order).
For each area: mean, the spread over the clip, how many frames repeat the one before (the recorder runs faster than
the game), and the mean jump between two DIFFERENT game frames, as a share of the mean. A steady surface: under 1 %.
No game needed: reads a recorded clip."""
import subprocess, sys
import numpy as np

clip = sys.argv[1]
for area in sys.argv[2:]:
    w, h, x, y = (int(v) for v in area.split(":"))
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", clip, "-vf", f"crop={w}:{h}:{x}:{y},scale=1:1:flags=area,format=gray16le",
                          "-f", "rawvideo", "-"], capture_output=True).stdout
    s = np.frombuffer(raw, np.uint16).astype(float) / 257.0
    d = np.abs(np.diff(s))
    new = d > 0.05                      # a new game frame (a repeated one differs only by the recorder's rounding)
    jump = d[new].mean() / s.mean() * 100 if new.any() else 0.0
    print(f"{area}: {len(s)} frames, mean {s.mean():.1f} of 255, lowest {s.min():.1f} highest {s.max():.1f}, "
          f"{(~new).sum()} repeats, mean jump between game frames {jump:.1f} % of the mean")
    print("   ", " ".join("%.0f" % v for v in s))
