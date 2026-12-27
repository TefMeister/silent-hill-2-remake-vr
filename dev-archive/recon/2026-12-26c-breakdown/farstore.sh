#!/usr/bin/env bash
# farstore.sh [named save] [sim] : the bounce light's far store refreshed in one frame of N (the plugin's farstore, b200+):
# the engine's card time for N = 1 2 1 4 1 8 1 (gputime.py, 8 s each). One fresh start; leaves the game RUNNING.
# [ID SH2-168]   2026-12-27
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
save="${1:-very-beginning-car-park}"; how="${2:-}"
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game is already running: quit.sh first"; exit 1; }
python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
echo "=== $save  $(date +%H:%M:%S)"
python "$DEV/recon/2026-12-22-wirepaint/start.py" $how 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; exit 2; }
sleep 25
for n in 1 2 1 4 1 8 1 2 1; do
  echo $n > "$P/sh2vr_farstore.txt"; sleep 7
  printf "one frame of %s: %s | frame %s\n" $n "$(python "$HERE/gputime.py" 8 | tail -1 | cut -c7-20)" "$(grep -a 'alive:' "$P/log.txt" | tail -1 | sed 's/.*frame [0-9]*, \([0-9.]* ms\).*/\1/')"
done
rm -f "$P/sh2vr_farstore.txt"; sleep 3
grep -a "farstore:" "$P/log.txt" | tail -3 | cut -c40-200
echo "DONE $(date +%H:%M:%S); the game is left running"
