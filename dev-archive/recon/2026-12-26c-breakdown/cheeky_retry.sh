#!/usr/bin/env bash
# cheeky_retry.sh : Cheeky Foveated DLSS, the fair retry [ID SH2-074] 2026-12-27. Its files must be in the profile and
# its OpenXR layer installed. On and off in ALTERNATING starts (the base drifts up to 0.6 ms between starts, so one
# start each proves nothing), first with the game's own DLSS file, then with NVIDIA's 310.7 where the heavier model K
# is timed A/B/A INSIDE each start (what the model costs with the picture foveated, and whole). The first start is
# expected to be running already with Cheeky on. Puts the game's own DLSS file back at the end.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
G="/c/Steam/steamapps/common/SILENT HILL 2/SHProto/Plugins/DLSS/Binaries/ThirdParty/Win64/nvngx_dlss.dll"
OLD="D:/SH2 builds/dlss-original-3.7.0.0-2026-12-27/nvngx_dlss.dll"; NEW="D:/SH2 builds/dlss-holding/release-310.7.0-from-nvidia/nvngx_dlss.dll"
O="$HERE/tools-very-beginning-car-park-sim-2044.tsv"
run() {   # run <on|off> <label> [extra test]
  if [ "$1" = on ]; then printf 'disableMod=0\n' > "$P/data/cheeky.txt"; else printf 'disableMod=1\n' > "$P/data/cheeky.txt"; fi
  tasklist | grep -qi "SHProto-Win64-Shipping" || { BIG=1 bash "$HERE/startsim.sh" 2>&1 | tail -1; sleep 30; }
  python "$HERE/breakdown.py" "$O" "$2, nothing switched (1): r.ContactShadows=1" "$2, nothing switched (2): r.ContactShadows=1" ${3:+"$3"} 2>&1 | cut -c1-48,118-215
  bash "$HERE/quit.sh" | head -1
}
run on  "RETRY old DLSS, Cheeky ON small centre, start 1"
run off "RETRY old DLSS, Cheeky OFF, start 2"
run on  "RETRY old DLSS, Cheeky ON small centre, start 3"
run off "RETRY old DLSS, Cheeky OFF, start 4"
cp "$NEW" "$G"
run on  "RETRY DLSS 310.7, Cheeky ON small centre, start 5" "RETRY DLSS 310.7 Cheeky ON, model 5 -> 11 (K): r.NGX.DLSS.Preset=11"
run off "RETRY DLSS 310.7, Cheeky OFF, start 6" "RETRY DLSS 310.7 Cheeky OFF, model 5 -> 11 (K): r.NGX.DLSS.Preset=11"
cp -p "$OLD" "$G"; cmp "$OLD" "$G" && echo "the game's own DLSS file is back"
echo DONE
