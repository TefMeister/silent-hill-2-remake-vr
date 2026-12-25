#!/bin/bash
# die-with.sh <sawnoff|tommy|revolver> -- James killed with THAT gun of ours in hand (SH2-127, SH2-130): two deadly blows, A at "You died",
# then the same gun drawn again: is the game alive, does the gun come, is its counter back (b194, 2026-12-25)
HERE="$(cd "$(dirname "$0")" && pwd)"; D="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"; L="$D/log.txt"; T="$(mktemp -d)"; from=$(wc -l < "$L")
printf '0.8 R=0.12,1.45,-0.35 L=-0.15,1.40,-0.35\n1.0\n' > "$T/hold.txt"; printf '0.2 a\n9.0\n' > "$T/a.txt"
echo "$1 draw" > "$D/sh2vr_newgun.txt"; sleep 2; python "$HERE/../../tools/sim/robot.py" "$(cygpath -m "$T/hold.txt")" > /dev/null
for b in 1 2; do echo "hit StrongHitDamage 200" > "$D/sh2vr_newgun.txt"; sleep 5; done; sleep 14
python "$HERE/../../tools/sim/robot.py" "$(cygpath -m "$T/a.txt")" > /dev/null; echo "$1 draw" > "$D/sh2vr_newgun.txt"; sleep 5
echo "== $1, $(date +%H:%M:%S)"; tail -n +"$from" "$L" | grep -a "watch: health\|ammo counter:\|newgun: DRAWN\|took the slot\|would not make\|EXCEPTION\|\[error\]" | sed 's/.*2026-12-25 \([0-9:]*\).*\[sh2vr\] /\1 /' | cut -c1-130
python "$HERE/inhand.py" 0.2; tasklist | grep -q SHProto-Win64 || echo "THE GAME IS GONE"; rm -rf "$T"
