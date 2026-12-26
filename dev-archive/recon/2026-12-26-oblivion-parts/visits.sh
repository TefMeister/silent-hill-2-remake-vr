#!/usr/bin/env bash
# visits.sh "<label>|<setting line>;<setting line>" ... : one FRESH start of the game per test, then the car-park path once there and back.
# The first-visit stutter exists once per start of the game, so every engine switch needs its own start. For each test: the game closed by its
# console quit, the test's lines added to the profile's sh2vr_devcvars.txt (the file put back byte for byte afterwards), the game started on the
# pretend headset from the save very-beginning-car-park (saveswap.py start, done before this script), the stutter recorder on at 14 ms,
# 20 s of standing, the path (follow.py), the result (legs.py). A label with no lines = the game as it is.
# VR Bench must be on (vrbench.py start <exe>). [ID SH2-064] [ID SH2-049]   2026-12-26
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
quit_game() {
  python $L/livecheck.py quitting silent-hill-2-remake-vr >/dev/null 2>&1
  curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
  for i in $(seq 1 30); do tasklist | grep -qi "SHProto-Win64-Shipping" || break; sleep 2; done
  tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game did not go in 60 s: force-closed"; taskkill //F //IM SHProto-Win64-Shipping.exe >/dev/null; }
  sleep 8; taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
}
cp "$P/sh2vr_devcvars.txt" "$HERE/devcvars-before-visits.txt"
for test in "$@"; do
  label="${test%%|*}"; lines="${test#*|}"; [ "$lines" = "$test" ] && lines=""
  quit_game
  cp "$HERE/devcvars-before-visits.txt" "$P/sh2vr_devcvars.txt"
  if [ -n "$lines" ]; then printf "\n# visits.sh test %s, gone again when it ends\n%s\n" "$label" "$(echo "$lines" | tr ';' '\n')" >> "$P/sh2vr_devcvars.txt"; fi
  rm -f "$P/sh2vr_hitchlog.txt"   # off through the load: the recorder writes 600 lines at most, and a load uses them all up
  python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
  echo "=== $label  $(date +%H:%M:%S)  ${lines:-(the game as it is)}"
  python "$DEV/recon/2026-12-22-wirepaint/start.py" sim 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY"
  tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE (a crash at the start?)"; continue; }
  sleep 12; printf "14\n" > "$P/sh2vr_hitchlog.txt"; sleep 8
  [ -n "$lines" ] && grep -E "devcvar|cvar" "$P/log.txt" | grep -F -e "$(echo "$lines" | tr ';' '\n' | head -1 | cut -d' ' -f1)" | tail -1 | cut -c25-200
  cp "$P/log.txt" "$HERE/visit-$label-startlog.txt" 2>/dev/null
  ( cd "$HERE" && python follow.py "$label" carpark-loop.tsv 1 2>&1 | grep -E "pass|JAMES|NO HEARTBEAT" ; python legs.py "route-$label.tsv" 14.0 | tail -4 )
  cp "$P/log.txt" "$HERE/visit-$label-log.txt"
done
cp "$HERE/devcvars-before-visits.txt" "$P/sh2vr_devcvars.txt"
cmp -s "$HERE/devcvars-before-visits.txt" "$P/sh2vr_devcvars.txt" && echo "the settings file is back as it was"
echo "ALL DONE $(date +%H:%M:%S); the game is left running"
