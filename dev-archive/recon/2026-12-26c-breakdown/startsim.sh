#!/usr/bin/env bash
# startsim.sh [named save] : one fresh start on the PRETEND headset at a named save, nothing else; leaves the game
# RUNNING (quit.sh closes it and puts the saves back).
#   BIG=1 startsim.sh ...                   the pretend headset at 2044 x 2249 an eye (config.txt 1.42; put 1.000000 back after)
#   PROFILE_SET="Adv_X=N ..." startsim.sh   the game's own menu settings for this run (tools/profile_set.py), set AFTER the
#                                           saves are swapped (saveswap swaps the profile file too); quit.sh's saveswap end puts the old profile back
#   BENCH=1 startsim.sh ...                 VR Bench switched on BEFORE the start, so the robot's hands, sticks and buttons reach the game (robot.py, draw.py); quit.sh switches it off (2027-01-01, SH2-233)
# [ID SH2-170]   2026-12-27
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
save="${1:-very-beginning-car-park}"
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game is already running: quit.sh first"; exit 1; }
python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
[ -n "${BIG:-}" ] && sed -i 's/^OpenXR_ResolutionScale=.*/OpenXR_ResolutionScale=1.420000/' "$APPDATA/UnrealVRMod/SHProto-Win64-Shipping/config.txt"
[ -n "${PROFILE_SET:-}" ] && python "$DEV/tools/profile_set.py" $PROFILE_SET
[ -n "${BENCH:-}" ] && python ~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench/vrbench.py start "C:/Steam/steamapps/common/SILENT HILL 2/SHProto/Binaries/Win64/SHProto-Win64-Shipping.exe" 2>&1 | tail -1
[ -n "${BENCH:-}" ] && rm -f "$(python -c "import os,sys;sys.path.insert(0,os.path.expanduser('~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench'));import vb_settings as S;print(S.INPUT_FILE)")"   # the last run's hand file would still be obeyed
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
echo "=== $save  $(date +%H:%M:%S)"
python "$DEV/recon/2026-12-22-wirepaint/start.py" sim 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; exit 2; }
echo "STARTED $save $(date +%H:%M:%S); the game is left running"
