#!/usr/bin/env bash
# again.sh [sim|robot]: the same build once more: the game closed by its console quit, then started again into play.
#   robot = the REAL headset with VR Bench's robot hands (2026-12-25; the headset on the desk);
#   no word = the REAL headset (VR Bench switched off first);  sim = the pretend headset with VR Bench's robot hands.
# No build, no snap.
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
for i in $(seq 1 45); do tasklist | grep -qi "SHProto-Win64-Shipping" || break; sleep 2; done
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game did not go in 90 s: force-closed"; taskkill //F //IM SHProto-Win64-Shipping.exe >/dev/null; sleep 5; }
taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
sleep 3
MODE="${1:-}"; HEAD="$MODE"; [ "$MODE" = robot ] && HEAD=""
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &   # the person keeps the front window, the game runs on behind it
if [ "$MODE" = sim ] || [ "$MODE" = robot ]; then
    python "$L/vrbench/vrbench.py" start "C:/Steam/steamapps/common/SILENT HILL 2/SHProto/Binaries/Win64/SHProto-Win64-Shipping.exe" 2>&1 | tail -2
    rm -f "$(python -c "import os,sys;sys.path.insert(0,os.path.expanduser('~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench'));import vb_settings as S;print(S.INPUT_FILE)")"
else
    python "$L/vrbench/vrbench.py" stop 2>&1 | tail -1
fi
echo status > "$APPDATA/UnrealVRMod/SHProto-Win64-Shipping/sh2vr_newgun.txt"
python "$DEV/recon/2026-12-22-wirepaint/start.py" $HEAD 2>&1 | grep -E "IN PLAY|FAILED|HEADSET|STARTING"
