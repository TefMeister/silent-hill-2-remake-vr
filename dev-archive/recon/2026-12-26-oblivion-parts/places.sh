#!/usr/bin/env bash
# places.sh <named save> ... : for each save, one fresh start on the REAL headset on the desk, standing where the save puts James:
# which thread or the graphics card holds the frame (threads_real.py), then the big parts of the picture off and on (cvar_ab.py).
# Run after the game is closed and `saveswap.py end` is done; leaves the game running on the last save (close it, then `saveswap.py end`).
# [ID SH2-155]   2026-12-26
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
quit_game() {
  tasklist | grep -qi "SHProto-Win64-Shipping" || return 0
  python $L/livecheck.py quitting silent-hill-2-remake-vr >/dev/null 2>&1
  curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
  for i in $(seq 1 30); do tasklist | grep -qi "SHProto-Win64-Shipping" || break; sleep 2; done
  tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game did not go in 60 s: force-closed"; taskkill //F //IM SHProto-Win64-Shipping.exe >/dev/null; }
  sleep 8; taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
}
first=1
for save in "$@"; do
  quit_game
  [ $first = 1 ] || python "$DEV/tools/saveswap.py" end 2>&1 | tail -1
  first=0
  python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
  rm -f "$P/sh2vr_hitchlog.txt"
  python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
  echo "=== $save  $(date +%H:%M:%S)"
  python "$DEV/recon/2026-12-22-wirepaint/start.py" 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
  tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; continue; }
  sleep 25
  if tail -c 4000 "$P/log.txt" | grep -a "alive:" | tail -1 | grep -q "headset off"; then echo "  THE HEADSET IS ASLEEP: stopped"; break; fi
  python "$DEV/tools/optimiser/threads_real.py" 15 6
  python "$DEV/tools/optimiser/cvar_ab.py" "fog OFF (diag): r.VolumetricFog=0" "bounce light OFF (diag): r.Lumen.DiffuseIndirect.Allow=0" \
    "shadows OFF (diag): r.ShadowQuality=0" "inner size 50 (diag): r.ScreenPercentage=50" "view distance 1: r.ViewDistanceScale=1" \
    "fog 10 + depth 64: r.VolumetricFog.GridPixelSize=10 r.VolumetricFog.GridSizeZ=64" "AO off (diag): r.AmbientOcclusionLevels=0" | cut -c1-110
  grep -a "alive:" "$P/log.txt" | tail -1 | cut -c60-130
done
echo "ALL DONE $(date +%H:%M:%S); the game is left running"
