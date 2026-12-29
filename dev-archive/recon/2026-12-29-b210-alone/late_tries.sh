#!/usr/bin/env bash
# late_tries.sh <label> <tries> [late seconds, 9] : New Game with a LATE key on the pretend headset, <tries> times. [ID SH2-142, F-665; SH2-145, F-668]
# A try is over 45 s after the cutscene began AND 155 s after the program's start (the streaming crash of SH2-145 comes at 136 to 141 s),
# or when the game is gone. The caller has a save swap in force (saveswap.py start) and puts it back (quit.sh). 2026-12-29
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; R="$HERE/.."; L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"; OUT="${OUTDIR:-D:/claude video game stuff/sh2-b210-alone}"; mkdir -p "$OUT"
EXE="SHProto-Win64-Shipping"; up() { tasklist | grep -qi "$EXE"; }
python "$R/../tools/saveswap.py" status | grep -q "no swap" && { echo "no save swap in force: saveswap.py start first"; exit 1; }
for i in $(seq 1 "$2"); do
  if up; then
    python $L/livecheck.py quitting silent-hill-2-remake-vr >/dev/null 2>&1
    curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
    for k in $(seq 1 40); do up || break; sleep 1; done
  fi
  up && { echo "the last game did not go: stopped"; exit 1; }
  sleep 7; taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
  python "$R/../tools/sim/frontback.py" 200 >/dev/null 2>&1 &
  T0=$(date +%s)
  ( cd "$R/2026-12-09f-first-person" && python launch.py sim ) > "$OUT/$1-try$i-launch.txt" 2>&1
  python "$R/2026-12-04b-flashlight-menu/newgame.py" late "${3:-9}" > "$OUT/$1-try$i-newgame.txt" 2>&1 &
  NG=$!; verdict="NO CUTSCENE in 240 s"
  AGE0=$(powershell -NoProfile -c "[int]((Get-Date) - (Get-Process $EXE -ErrorAction SilentlyContinue | select -First 1).StartTime).TotalSeconds" 2>/dev/null | tr -d '\r'); BORN=$(( $(date +%s) - ${AGE0:-0} ))
  while [ $(( $(date +%s) - T0 )) -lt 300 ]; do
    sleep 1; AGE=$(( $(date +%s) - BORN ))
    if ! up; then verdict="THE GAME IS GONE at $AGE s"; break; fi
    if grep -q "cutscreen: cutscene began" "$P/log.txt"; then
      : "${CUT:=$(date +%s)}"
      if [ $(( $(date +%s) - CUT )) -ge "${AFTER_CUT:-45}" ] && [ $AGE -ge "${MIN_AGE:-155}" ]; then verdict="clean: running at $AGE s, $(( $(date +%s) - CUT )) s into the cutscene"; break; fi
    fi
  done
  unset CUT; kill $NG 2>/dev/null
  cp "$P/log.txt" "$OUT/$1-try$i-log.txt"
  echo "$1 try $i $(date +%H:%M:%S): $verdict | $(grep 'late key' "$OUT/$1-try$i-newgame.txt" | cut -c9-)"
  python "$HERE/newgame_read.py" "$OUT/$1-try$i-log.txt"; case "$verdict" in *GONE*) sleep 6; python "$HERE/crash_top.py" 5;; esac
done
