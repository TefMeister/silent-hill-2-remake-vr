#!/usr/bin/env bash
# hits.sh <gun> ... (SH2-127): each of our guns drawn, then every kind of enemy blow and two dodges; stops when the game is gone.
# `hits.sh bare <gun>` first takes the name away (dev command names 0): the fault itself. Throwaway save only.
D="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"; HERE="$(cd "$(dirname "$0")" && pwd)"; C="$D/sh2vr_newgun.txt"; TOOLS="$HERE/../../tools/sim"
alive() { tasklist | grep -q "SHProto-Win64" || { echo "THE GAME IS GONE at $(date +%H:%M:%S) after: $1"; exit 1; }; }
say() { echo "$1" > "$C"; sleep "${2:-1.2}"; }
NAMES=1; [ "${1:-}" = bare ] && { NAMES=0; shift; }
printf '0.12 rsc ls=0,-1 say=dodge\n1.4\n0.12 lsc\n0.12 rsc say=dodge-run-on-no-stick\n1.4\n0.12 lsc\n' > "$D/../dodge2.txt"
say "names $NAMES"
for g in "$@"; do
  say "$g draw" 2.5; python "$HERE/gunname.py" read | cut -c1-90
  for k in ${KINDS:-FrontHitDamage StrongHitDamage LoseBalanceDamage KnockDownDamage GrabDamage PukeDamage SteamDamage}; do
    say "hit $k 5" "${WAIT:-2.2}"; alive "$g, hit $k"
    echo "$(grep -a "devhit: $k: asked" "$D/log.txt" | tail -1 | cut -d']' -f6- | cut -c1-110) | $(python "$HERE/hurt.py" health 2>/dev/null | tail -1 | cut -c1-13)"
    python "$HERE/hurt.py" heal >/dev/null 2>&1
  done
  [ -n "${NODODGE:-}" ] || { python "$TOOLS/robot.py" "$D/../dodge2.txt" | grep -v "^$" | cut -c1-80; sleep 1; alive "$g, dodge"; }
done
rm -f "$D/../dodge2.txt"; echo "all done, the game lives, $(date +%H:%M:%S)"
