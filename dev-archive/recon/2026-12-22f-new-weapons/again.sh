#!/usr/bin/env bash
# again.sh: the same build once more: the game closed by its console quit, started again on the pretend headset, the
# enemies slowed and the pistol given (prep.py) as soon as the level is up. No build, no snap.
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
python ~/github-backups/_lanes-next-wt/plugins/lanes/tools/livecheck.py quitting silent-hill-2-remake-vr >/dev/null 2>&1
curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
for i in $(seq 1 45); do tasklist | grep -qi "SHProto-Win64-Shipping" || break; sleep 2; done
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game did not go in 90 s: force-closed"; taskkill //F //IM SHProto-Win64-Shipping.exe >/dev/null; sleep 5; }
taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
sleep 3
echo status > "$APPDATA/UnrealVRMod/SHProto-Win64-Shipping/sh2vr_newgun.txt"
(sleep 45; python "$HERE/prep.py") &
python "$DEV/recon/2026-12-22-wirepaint/start.py" sim 2>&1 | grep -E "IN PLAY|FAILED|HEADSET|STARTING"
wait
