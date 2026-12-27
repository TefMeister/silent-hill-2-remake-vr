#!/usr/bin/env bash
# startsim.sh [named save] : one fresh start on the PRETEND headset at a named save, nothing else; leaves the game
# RUNNING (quit.sh closes it and puts the saves back). The bigger picture is set afterwards with big.sh.
# [ID SH2-170]   2026-12-27
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
save="${1:-very-beginning-car-park}"
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game is already running: quit.sh first"; exit 1; }
python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
echo "=== $save  $(date +%H:%M:%S)"
python "$DEV/recon/2026-12-22-wirepaint/start.py" sim 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; exit 2; }
echo "STARTED $save $(date +%H:%M:%S); the game is left running"
