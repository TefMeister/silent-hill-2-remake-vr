"""shot.py [name] [wait_s]: wait, then grab the pretend headset's picture and save a small copy for a look."""
import os, sys, time
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import vb_sim
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__))
name = sys.argv[1] if len(sys.argv) > 1 else "s"
if len(sys.argv) > 2: time.sleep(float(sys.argv[2]))
p = os.path.join(D, name + ".png")
vb_sim.screenshot(p)
im = Image.open(p); im.thumbnail((900, 500)); im.save(os.path.join(D, name + "s.png"))
print(os.path.join(D, name + "s.png"))
