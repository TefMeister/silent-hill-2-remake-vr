#!/usr/bin/env bash
# cycle.sh <N> "<title>" "<feature>" "<note>": close the game by its console quit, wait until it is gone, install the
# built plugin, save it as build N, start again on the real headset, James to the flower shop spot.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
rm -f "$APPDATA/UnrealVRMod/SHProto-Win64-Shipping/sh2vr_turn.txt"
curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
for i in $(seq 1 45); do tasklist | grep -qi "SHProto-Win64-Shipping" || break; sleep 2; done
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game did not go in 90 s: force-closed"; taskkill //F //IM SHProto-Win64-Shipping.exe >/dev/null; sleep 5; }
taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
sleep 3
bash "$DEV/native/tools/build.sh" --deploy 2>&1 | grep -E "error|FAILED|installed plugins|running" 
python $L/builds.py snap silent-hill-2-remake-vr "$2" --feature "$3" --note "$4" 2>&1 | tail -1
python "$DEV/recon/2026-12-22-wirepaint/start.py" 2>&1 | grep -E "IN PLAY|FAILED|HEADSET"
python "$DEV/recon/2026-12-22-wirepaint/goto.py" 3565 49461
