# Changed live and not put back

Every live change during a headset session goes here the moment it is made, and comes off when it is put back
(Tefa 2026-12-21: "keep tabs on what you turn off without turning back on, so if something looks off, we know what
it can be"). The reply carries the same list.

| Since | What | Was | Now | Put back how |
| --- | --- | --- | --- | --- |
| 2026-12-25 19:4x (game closed) | three measuring switches of the solved SH2-045: `sh2vr_cmdcount.txt`, `sh2vr_reflprobe.txt`, `sh2vr_rdglist.txt` | on since 12-18 / 12-19 | off | they lie in `sh2vr_switched-off-2026-12-25/` in the profile: move them back up |
| 2026-12-22 03:0x | b146: the power lines painted into the reflection (`sh2vr_wirepaint.txt`: radius 1.2, dark 0.9, fog 60; `sh2vr_wirespans.txt`) and the old hidden bars off (`sh2vr_nowires.txt`) | the b139 bars | the painted wires, left ON for Tefa's wear | take `sh2vr_wirepaint.txt` and `sh2vr_nowires.txt` out of the profile (live, no restart) |

Put back already: the installed b139 power-line table, 22:4x (the 3-piece 0.6 cm table looked worse: long bars turned into a chain of big black blocks); power-line table restored from its backup (thick 1.5, fade_from 2; 0.6 / 1.0 / no thinning all showed dashed ovals) 2026-12-21 22:3x; `r.AllowOcclusionQueries` 0 -> 1 (2026-12-21 22:2x; did not cure SH2-091).

## 2026-12-27 10:12: b202 installed (pretend headset session, SH2-170)
- plugins/sh2vr.dll: b201 + the picture tool's "out" mode (the finished eye picture at full size). Nothing changes without sh2vr_eyeshot.txt. Backup of what it replaced: "D:/SH2 builds/_backup-2026-12-27-1012-before-sh2vr-deploy".
- Put back at the end, checked: sh2vr_devcvars.txt (byte for byte), the injector's config.txt (OpenXR_ResolutionScale 1.000000), the pretend headset's settings.json, the saves (14 files the same by hash). No switch file left (eyeshot, farstore).
- The game's DLSS file is still its own 3.7.0.0.
- 2026-12-27 10:55 to 11:05: the game's nvngx_dlss.dll was 310.7.0.0 for one start (SH2-170), then its own 3.7.0.0 was put back (same hash as the copy in "D:/SH2 builds/dlss-original-3.7.0.0-2026-12-27"). PlayerProfile.sav was changed for single runs only and is byte for byte the copy of 10:48 again.
- 2026-12-27 11:55 to 12:15: b203 = Cheeky Foveated DLSS 0.7.0 in the profile, b204 = out again (SH2-074). ⚠️ Its OpenXR layer ("Cheeky OpenXR Support", PC-wide) is STILL installed: its uninstaller wants a Yes click. OFXR-Bridge ran from "D:/SH2 builds/tools-holding/ofxr/unpacked" for one start and left nothing behind but its settings folder in the local app data (SH2-075). GameUserSettings.ini and PlayerProfile.sav byte for byte as before.

## 2026-12-29 11:44 to 11:58: b213 of the build history installed (pretend headset session, SH2-149)
- plugins/sh2vr.dll: b212 + the list of placed things (PL-001, the mannequin asleep behind the table in the room after the first enemy; The Twisted Nightmare only). data/sh2vr_places.txt is new in the profile. Backups of what was replaced: "D:/SH2 builds/_backup-2026-12-29-1144-before-sh2vr-deploy", "-1150-", "-1153-".
- Put back at the end, checked: the saves (14 files the same by hash); sh2vr_profile.txt (written `vanilla` for one start, removed: there was none before); sh2vr_placecmd.txt and the profile's own sh2vr_places.txt (test files, removed).
- New named save `mannequin-room-door` (saveswap).

## 2026-12-29 17:33 to 18:33: b216 of the build history installed (pretend headset session, SH2-092, 151, 197, 198, 200)
- plugins/sh2vr.dll, scripts/main.lua, scripts/sh2vr_bridge.lua, data/sh2vr_places.txt (PL-002 with 7 bullets, PL-003 the med box moved). Backups of what was replaced: "D:/SH2 builds/_backup-2026-12-29-17..18..-before-sh2vr-deploy".
- Put back at the end, checked: the saves (14 files the same by hash); sh2vr_profile.txt (written `vanilla` for one start, removed); sh2vr_cuttune.txt, sh2vr_nofade.txt, the profile's own sh2vr_places.txt (test files, removed).
- 19:02, on Tefa's yes ("15 yes of course"): the game's nvngx_dlss.dll is NVIDIA's NORMAL copy of 310.7.0 now (sha256 be6e434a94ca). Taken out and kept: the developer copy, "D:/SH2 builds/dlss-developer-copy-310.7.0-taken-out-2026-12-29"; the game's own 3.7.0.0: "D:/SH2 builds/dlss-original-3.7.0.0-2026-12-27".

## 2027-01-01 19:21 to 19:50: b266, then b267 of the build history installed (real headset on the desk, SH2-082)
- plugins/sh2vr.dll only. Backups of what was replaced: "D:/SH2 builds/_backup-2027-01-01-19..-before-sh2vr-deploy" (two).
- Put back at the end, checked: the saves (14 files the same by hash, twice); sh2vr_finestore.txt (a test file, removed: b267 needs none). Pictures kept in "D:/SH2 builds/sh2-082-finestore".

## 2027-01-02 14:45: b271 installed (/pd, no game running, SH2-082)
- plugins/sh2vr.dll: b270 + the strip fill (`stripfill`), which does nothing without `sh2vr_stripfill.txt` in the profile. No switch file was added. Backup of what it replaced: "D:/SH2 builds/_backup-2027-01-02-1445-before-sh2vr-deploy" (undo: build.sh --undo). Not run by anybody yet.
