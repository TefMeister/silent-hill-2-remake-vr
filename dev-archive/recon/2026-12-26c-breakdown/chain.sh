#!/usr/bin/env bash
# chain.sh [sim] <save> ... : for each named save, one fresh start: the step table with names (steps.sh, name_steps.py),
# then the far store in one frame of 1 / 4 / 1 / 8 / 1 by the frame time, then the game's own quit. Unattended.
# [ID SH2-163] [ID SH2-168]   2026-12-27
HERE="$(cd "$(dirname "$0")" && pwd)"; P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
how=""; [ "${1:-}" = sim ] && { how=sim; shift; }
for save in "$@"; do
  bash "$HERE/steps.sh" "$save" $how 2>&1 | cut -c1-110 || true
  if tasklist | grep -qi "SHProto-Win64-Shipping"; then
    out="$HERE/steps-$save${how:+-$how}"
    python "$HERE/name_steps.py" "$out" > "$out/NAMED.txt" 2>&1; sed -n '/per part/,$p' "$out/NAMED.txt"
    for n in 1 4 1 8 1; do echo $n > "$P/sh2vr_farstore.txt"; sleep 14; printf "far store, one frame of %s: frame %s, card %s\n" $n "$(grep -a 'alive:' "$P/log.txt" | tail -1 | sed 's/.*frame [0-9]*, \([0-9.]* ms\).*/\1/')" "$(python "$HERE/gputime.py" 6 | tail -1 | cut -c12-20)"; done
    rm -f "$P/sh2vr_farstore.txt"
  fi
  bash "$HERE/quit.sh" 2>&1 | tail -2
done
echo "CHAIN DONE $(date +%H:%M:%S)"
