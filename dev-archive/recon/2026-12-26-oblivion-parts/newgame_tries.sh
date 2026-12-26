#!/usr/bin/env bash
# newgame_tries.sh <label> <tries> : New Game on the pretend headset <tries> times; does the opening cutscene's first frame crash the game?
# Each try: the game closed, started (launch.py sim), New Game by posted keys (newgame.py), then watched until 45 s after the mod's
# "cutscene began" line or until the game is gone. One line a try. Switch files are set by the caller BEFORE this runs.
# [ID SH2-142 / F-665]   2026-12-26
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; R="$HERE/.."
L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
for i in $(seq 1 "$2"); do
  python $L/livecheck.py quitting silent-hill-2-remake-vr >/dev/null 2>&1
  curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
  for k in $(seq 1 30); do tasklist | grep -qi "SHProto-Win64-Shipping" || break; sleep 2; done
  sleep 8; taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
  python "$R/../tools/sim/frontback.py" 200 >/dev/null 2>&1 &
  ( cd "$R/2026-12-09f-first-person" && python launch.py sim >/dev/null 2>&1 )
  ( cd "$R/2026-12-04b-flashlight-menu" && python newgame.py >/dev/null 2>&1 ) &
  NG=$!
  verdict="no cutscene seen in 200 s"
  for k in $(seq 1 100); do
    sleep 2
    tasklist | grep -qi "SHProto-Win64-Shipping" || { verdict="THE GAME IS GONE: $(grep -E 'cutevent: [0-9.]+ s, (camera cut|play)' "$P/log.txt" | tail -1 | cut -c25-60)"; break; }
    if grep -q "cutscreen: cutscene began" "$P/log.txt"; then
      sleep 45
      if tasklist | grep -qi "SHProto-Win64-Shipping"; then verdict="clean: 45 s into the cutscene and running"; else verdict="THE GAME WENT within 45 s of the cutscene's start"; fi
      break
    fi
  done
  kill $NG 2>/dev/null; taskkill //F //FI "WINDOWTITLE eq newgame*" >/dev/null 2>&1
  echo "$1 try $i $(date +%H:%M:%S): $verdict | $(grep -E 'camera cut' "$P/log.txt" | head -1 | grep -o -E 'BLACK NOW|THE LAST GAMEPLAY FRAME HELD')"
  cp "$P/log.txt" "$HERE/newgame-$1-try$i-log.txt"
done
