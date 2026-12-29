"""dlsstext.py : is NVIDIA's developer text gone from the picture? One picture in play, one in the radio cutscene, their lower right parts enlarged; which DLSS file the game holds, and the picture model asked for. [SH2-199, F-784]"""
import subprocess, time, mq, radio as r, trial as t
from PIL import Image, ImageOps
OUT = "D:/claude video game stuff/sh2-cutscene-end/"
print("model asked for:", r.lua('local v = uevr.api:get_console_manager():find_variable("r.NGX.DLSS.Preset"); return v and v:get_int() or "not found"'))
print(subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process SHProto-Win64-Shipping | ForEach-Object { $_.Modules } | Where-Object { $_.ModuleName -like 'nvngx*' } | ForEach-Object { $_.ModuleName + ' | ' + $_.FileVersionInfo.FileVersion + ' | ' + (Get-Item $_.FileName).Length + ' bytes | ' + $_.FileName }"], capture_output=True, text=True).stdout.strip())
t.raw_head(0.0); time.sleep(0.5); mq.shot(OUT + "dlss-play.png"); a = r.player(); sp = mq.field(mq.field(a, "LevelSequenceActor")["address"], "SequencePlayer")["address"]
r.setf(a, "bPlayOnlyOnce", False); r.setf(a, "bPlayedOnce", False); print("scene:", mq.call(a, "Activate")); time.sleep(7.0); mq.shot(OUT + "dlss-scene.png"); mq.call(sp, "JumpToSeconds", {"TimeInSeconds": 34.6})
p = [Image.open(OUT + n).convert("RGB") for n in ("desk0.png", "dlss-play.png", "dlss-scene.png")]; print([i.size for i in p])
rows = []
for i in p[:2]: w, h = i.size; rows.append(i.crop((int(w * .55), int(h * .80), w, h)).resize((1400, int(1400 * h * .20 / (w * .45)))))
i = p[2]; w, h = i.size; rows.append(i.resize((1400, int(1400 * h / w))))
s = Image.new("RGB", (1400, sum(x.height + 6 for x in rows)), (255, 0, 0)); y = 0
for x in rows: s.paste(ImageOps.autocontrast(x, cutoff=0.5), (0, y)); y += x.height + 6
s.save(OUT + "dlss-text.jpg", quality=90)
