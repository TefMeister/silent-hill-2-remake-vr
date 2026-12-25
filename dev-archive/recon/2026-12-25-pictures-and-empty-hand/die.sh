#!/bin/bash
# die.sh <times> -- James killed the enemies' way (two deadly blows: the first leaves him 1 health), the "You died" screen answered with A,
# the revolver drawn by the right hip: which classes the game loaded again, whether the gun's counter is back and the flat one away
# (F-599, 2026-12-25). An automatic save must have been asked for in this run first (autosave.py), or the last one is loaded.
HERE="$(cd "$(dirname "$0")" && pwd)"; D="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"; L="$D/log.txt"; T="$(mktemp -d)"
printf '0.5 R=0.12,1.45,-0.35 L=-0.15,1.40,-0.35\n0.2 a\n9.0\n0.8 R=0.20,1.35,-0.10\n0.9 rg\n1.5\n0.8 R=0.12,1.45,-0.35\n2.5\n' > "$T/up.txt"
for i in $(seq 1 "${1:-1}"); do
    from=$(wc -l < "$L")
    for b in 1 2; do echo "hit StrongHitDamage 200" > "$D/sh2vr_newgun.txt"; sleep 5; done
    sleep 14; python "$HERE/../../tools/sim/robot.py" "$(cygpath -m "$T/up.txt")" > /dev/null
    echo "== death $i, $(date +%H:%M:%S)"
    tail -n +"$from" "$L" | grep -a "ue: the class\|ammo counter:\|newgun: DRAWN\|EXCEPTION" | sed 's/.*\[sh2vr\] //' | sed 's/WidgetBlueprintGeneratedClass .*\.\|BlueprintGeneratedClass .*\.//' | cut -c1-170
    python "$HERE/inhand.py" 0.2; tasklist | grep -q SHProto-Win64 || { echo "THE GAME IS GONE"; break; }
done
rm -rf "$T"
