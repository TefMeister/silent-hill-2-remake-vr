#!/bin/bash
# soak.sh <rounds> -- a long session without anybody (SH2-122): soak.txt again and again, every third round James dies and is loaded, every
# fourth an automatic save; one line a round: the clock, the game's memory, its frame time, crashes and our own warnings so far
HERE="$(cd "$(dirname "$0")" && pwd)"; L="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping/log.txt"
for i in $(seq 1 "${1:-10}"); do
    python "$HERE/hurt.py" heal > /dev/null 2>&1; python "$HERE/../../tools/sim/robot.py" "$(cygpath -m "$HERE/soak.txt")" > /dev/null 2>&1
    [ $((i % 4)) = 0 ] && python "$HERE/autosave.py" > /dev/null 2>&1
    [ $((i % 3)) = 0 ] && bash "$HERE/die.sh" 1 > /dev/null 2>&1
    mem=$(tasklist //FI "IMAGENAME eq SHProto-Win64-Shipping.exe" //NH 2>/dev/null | grep -o "[0-9.,]* K" | tr -d '., K')
    [ -z "$mem" ] && { echo "$(date +%H:%M:%S) round $i: THE GAME IS GONE"; exit 1; }
    echo "$(date +%H:%M:%S) round $i: memory $((mem / 1024)) MB, $(grep -a 'alive: frame' "$L" | tail -1 | grep -o '[0-9.]* ms avg'), exceptions $(grep -a -c 'EXCEPTION\|Exception' "$L"), switched off by somebody else $(grep -a -c 'switched off by somebody else' "$L"), warnings $(grep -a -c '\[warning\] \[Plugin\] \[sh2vr\]' "$L")"
done
