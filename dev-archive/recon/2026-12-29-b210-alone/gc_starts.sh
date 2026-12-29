#!/usr/bin/env bash
# gc_starts.sh <label> <starts> [seconds between clean-ups, 3] : fresh starts (Continue) on the pretend headset with the engine's clean-up of unused
# objects every few seconds instead of every 61.1, so one start meets the moment of SH2-145 many times. Needs b211 or later (modeguard).
# Each start runs until 155 s after the program's start. One line a start: did the guards have to step in, did it crash? The settings file
# gets one line for this and is put back as it was. The caller has a save swap in force. [ID SH2-145, F-668]   2026-12-29
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; R="$HERE/.."; L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"; OUT="${OUTDIR:-D:/claude video game stuff/sh2-b210-alone}"; CV="$P/sh2vr_devcvars.txt"
EXE="SHProto-Win64-Shipping"; up() { tasklist | grep -qi "$EXE"; }
python "$R/../tools/saveswap.py" status | grep -q "no swap" && { echo "no save swap in force: saveswap.py start first"; exit 1; }
cp -p "$CV" "$OUT/devcvars-kept-$1.txt"; trap 'cp -p "$OUT/devcvars-kept-$1.txt" "$CV"' EXIT
printf '\ngc.TimeBetweenPurgingPendingKillObjects %s\n' "${3:-3}" >> "$CV"
for i in $(seq 1 "$2"); do
  if up; then
    python $L/livecheck.py quitting silent-hill-2-remake-vr >/dev/null 2>&1
    curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
    for k in $(seq 1 40); do up || break; sleep 1; done
  fi
  up && { echo "the last game did not go: stopped"; exit 1; }
  sleep 7; taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
  python "$R/../tools/sim/frontback.py" 200 >/dev/null 2>&1 &
  python "$R/2026-12-22-wirepaint/start.py" sim > "$OUT/$1-start$i-startlog.txt" 2>&1 &
  T0=$(date +%s); for k in $(seq 1 60); do up && break; sleep 0.5; done; BORN=$(date +%s); verdict="?"
  while :; do
    sleep 1; AGE=$(( $(date +%s) - BORN )); up || { verdict="THE GAME IS GONE at $AGE s"; break; }
    [ $AGE -ge "${MIN_AGE:-155}" ] && { verdict="running at $AGE s"; break; }
  done
  cp "$P/log.txt" "$OUT/$1-start$i-log.txt"; G="$OUT/$1-start$i-log.txt"
  echo "$1 start $i $(date +%H:%M:%S): $verdict | in play: $(grep -c 'alive:.*pawn yes' "$G") lines | modeguard $(grep -c 'modeguard: nobody' "$G"), volumeguard $(grep -c 'manager was missing' "$G") | clean-up every $(curl -s -m 5 'http://127.0.0.1:8899/api/console/cvar?name=gc.TimeBetweenPurgingPendingKillObjects' | grep -oE '"float": ?[0-9.]+' | grep -oE '[0-9.]+$') s"
  grep -h -m4 "modeguard: nobody" "$G" | cut -c28-520
  case "$verdict" in *GONE*) sleep 6; python "$HERE/crash_top.py" 5;; esac
done
