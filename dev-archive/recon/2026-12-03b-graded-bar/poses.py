"""poses.py <tag>: the right hand in front of the face at six turns, one cropped picture each, glued into sheet_poses_<tag>.jpg"""
import subprocess, sys, time
from PIL import Image
tag = sys.argv[1]
POSES = [(0, 0), (60, 0), (-60, 0), (0, 60), (0, -60), (60, 45), (-60, -45), (90, 0)]
ims = []
subprocess.run([sys.executable, "handpose.py", "-0.25", "0.35", "-0.30", "0", "0", "0"])
for yaw, pitch in POSES:
    subprocess.run([sys.executable, "handpose.py", "-0.05", "0.0", "-0.42", str(yaw), str(pitch)]); time.sleep(0.6)
    f = "pose_%s_%d_%d.png" % (tag, yaw, pitch)
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "gdigrab", "-framerate", "30", "-draw_mouse", "0", "-offset_x", "1300", "-offset_y", "300", "-video_size", "1300x700", "-i", "desktop", "-frames:v", "1", f])
    ims.append(Image.open(f).resize((650, 350)))
w, h = ims[0].size; sheet = Image.new("RGB", (w * 4, h * 2))
for i, im in enumerate(ims): sheet.paste(im, ((i % 4) * w, (i // 4) * h))
sheet.save("sheet_poses_%s.jpg" % tag, quality=88); print("sheet_poses_%s.jpg" % tag, POSES)
