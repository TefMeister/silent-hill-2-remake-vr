#!/usr/bin/env bash
# visits_real.sh "<label>|<setting line>;<setting line>" ... : visits.sh on the REAL headset lying on the desk (awake, Virtual Desktop
# connected, VR Bench ON for the stick: vrbench.py start <exe>). One FRESH start of the game per test, then the car-park path once there and back (follow_real.py: steered by
# VR Bench robot stick). Labels get "real-" in front, so last night's pretend-headset files stay. A start that ran flat (headset asleep)
# stops the whole script: frame times mean nothing then. saveswap.py start very-beginning-car-park is done BEFORE this script.
# [ID SH2-064] [ID SH2-049]   2026-12-26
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
cp "$P/sh2vr_devcvars.txt" "$HERE/devcvars-before-visits.txt"
for test in "$@"; do
  label="${test%%|*}"; lines="${test#*|}"; [ "$lines" = "$test" ] && lines=""; label="real-$label"
  quit_game
  cp "$HERE/devcvars-before-visits.txt" "$P/sh2vr_devcvars.txt"
  if [ -n "$lines" ]; then printf "\n# visits_real.sh test %s, gone again when it ends\n%s\n" "$label" "$(echo "$lines" | tr ';' '\n')" >> "$P/sh2vr_devcvars.txt"; fi
  rm -f "$P/sh2vr_hitchlog.txt"   # off through the load: the recorder writes 600 lines at most, and a load uses them all up
  python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
  echo "=== $label  $(date +%H:%M:%S)  ${lines:-(the game as it is)}"
  python "$DEV/recon/2026-12-22-wirepaint/start.py" 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET|STARTING"
  tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE (a crash at the start, or the headset was not there)"; continue; }
  sleep 12
  if tail -c 4000 "$P/log.txt" | grep -a "alive:" | tail -1 | grep -q "headset off"; then echo "  THE HEADSET IS ASLEEP (the mod says 'headset off'): stopped, nothing measured"; break; fi
  printf "%s\n" "${HITCH_MS:-14}" > "$P/sh2vr_hitchlog.txt"; sleep 8
  grep -a "alive:" "$P/log.txt" | tail -1 | cut -c25-230
  [ -n "$lines" ] && grep -a -E "devcvar|cvar" "$P/log.txt" | grep -F -e "$(echo "$lines" | tr ';' '\n' | head -1 | cut -d' ' -f1)" | tail -1 | cut -c25-200
  cp "$P/log.txt" "$HERE/visit-$label-startlog.txt" 2>/dev/null
  ( cd "$HERE" && python follow_real.py "$label" carpark-loop.tsv 1 2>&1 | grep -E "pass|JAMES|NO HEARTBEAT|Error|error" ; python legs.py "route-$label.tsv" "${HITCH_MS:-14}" | tail -4 )
  grep -a "alive:" "$P/log.txt" | tail -1 | cut -c25-230
  cp "$P/log.txt" "$HERE/visit-$label-log.txt"
done
cp "$HERE/devcvars-before-visits.txt" "$P/sh2vr_devcvars.txt"
cmp -s "$HERE/devcvars-before-visits.txt" "$P/sh2vr_devcvars.txt" && echo "the settings file is back as it was"
echo "ALL DONE $(date +%H:%M:%S); the game is left running"
