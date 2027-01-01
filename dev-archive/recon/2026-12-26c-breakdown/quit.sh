#!/usr/bin/env bash
# quit.sh : close the game by its own quit (the connector's console), then put the saves back. [ID SH2-163]
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
if tasklist | grep -qi "SHProto-Win64-Shipping"; then
  python $L/livecheck.py quitting silent-hill-2-remake-vr >/dev/null 2>&1
  curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
  for i in $(seq 1 30); do tasklist | grep -qi "SHProto-Win64-Shipping" || break; sleep 2; done
  if tasklist | grep -qi "SHProto-Win64-Shipping"; then echo "the game did not go in 60 s: force-closed"; taskkill //F //IM SHProto-Win64-Shipping.exe >/dev/null; else echo "closed by its own quit"; fi
  sleep 8; taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
fi
python "$DEV/tools/saveswap.py" end 2>&1 | tail -1
# 2026-12-29: our own switches for a test run go too, or the game would not pause behind other windows when Tefa plays, and every start would take a snapshot
python "$DEV/tools/sim/frontback.py" off >/dev/null; rm -f "$APPDATA/UnrealVRMod/SHProto-Win64-Shipping/sh2vr_eyeshot.txt"
python $L/vrbench/vrbench.py status 2>/dev/null | grep -qi "switched on" && python $L/vrbench/vrbench.py stop 2>&1 | tail -1
