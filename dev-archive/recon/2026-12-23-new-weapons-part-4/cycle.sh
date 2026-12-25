#!/usr/bin/env bash
# cycle.sh "<title>" "<feature ids>" "<note>": close the game by its console quit, wait until it is gone, install the built
# plugin, save it as the next numbered build, start again, into play. A 4th word `sim` = the pretend headset (VR Bench must be on); none = the REAL headset;
# `robot` = the REAL headset with VR Bench's robot hands (2026-12-25). The person keeps the front window (frontback.py).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
curl -s -m 5 -X POST -H "Content-Type: application/json" -d '{"command":"quit"}' http://127.0.0.1:8899/api/console/command >/dev/null
for i in $(seq 1 45); do tasklist | grep -qi "SHProto-Win64-Shipping" || break; sleep 2; done
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game did not go in 90 s: force-closed"; taskkill //F //IM SHProto-Win64-Shipping.exe >/dev/null; sleep 5; }
taskkill //F //IM CrashReportClient.exe >/dev/null 2>&1
sleep 3
bash "$DEV/native/tools/build.sh" --deploy 2>&1 | grep -E " error |FAILED|installed plugins"
python $L/builds.py snap silent-hill-2-remake-vr "$1" --feature "$2" --note "$3" 2>&1 | tail -1
HEAD="${4:-}"; [ "$HEAD" = robot ] && HEAD=""
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
[ "${4:-}" = robot ] && python "$L/vrbench/vrbench.py" start "C:/Steam/steamapps/common/SILENT HILL 2/SHProto/Binaries/Win64/SHProto-Win64-Shipping.exe" 2>&1 | tail -1
[ "${4:-}" = sim ] && rm -f "$(python -c "import os,sys;sys.path.insert(0,os.path.expanduser('~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench'));import vb_settings as S;print(S.INPUT_FILE)")"
python "$DEV/recon/2026-12-22-wirepaint/start.py" $HEAD 2>&1 | grep -E "IN PLAY|FAILED|HEADSET|STARTING"
