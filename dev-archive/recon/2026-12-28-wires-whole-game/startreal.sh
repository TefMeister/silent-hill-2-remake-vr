#!/usr/bin/env bash
# startreal.sh [named save] : one fresh start on the REAL headset lying on the desk (awake, Virtual Desktop connected) at a
# named save; leaves the game RUNNING (2026-12-26c-breakdown/quit.sh closes it and puts the saves back).
#   PROFILE_SET="Adv_X=N ..." startreal.sh   the game's own menu settings for this run (tools/profile_set.py), after the saves
#                                            are swapped (saveswap swaps the profile too)
# Stops when the game ran flat (headset asleep): nothing seen then counts. [ID SH2-065]   2026-12-28
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
save="${1:-very-beginning-car-park}"
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game is already running: quit.sh first"; exit 1; }
python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
[ -n "${PROFILE_SET:-}" ] && python "$DEV/tools/profile_set.py" $PROFILE_SET
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
echo "=== $save  $(date +%H:%M:%S)"
python "$DEV/recon/2026-12-22-wirepaint/start.py" 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; exit 2; }
sleep 12
grep -a "alive:" "$P/log.txt" | tail -1 | cut -c25-260
grep -a "alive:" "$P/log.txt" | tail -1 | grep -q "headset off" && { echo "  THE HEADSET IS ASLEEP (the mod says 'headset off')"; exit 3; }
echo "STARTED $save $(date +%H:%M:%S); the game is left running"
