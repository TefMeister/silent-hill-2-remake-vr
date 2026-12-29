#!/usr/bin/env bash
# garage_runs.sh ab | walk | abab | long | c : the garage on the road to town, pretend headset. [ID SH2-179, F-753; SH2-184, F-762]   2026-12-29
#   ab = Shaders and Shadows raised in the game's own menu (2 = High). a: as installed; b: our tuning off and the game's own 300 probes back
#        (what the flashing was seen with); a2: as installed again. Standing 20 s, walking 30 s, no snapshots. One start for all three.
#   walk = a and b, VR Bench on, 4 s standing and 44 s walking to and fro (the ab run of 03:47 stood still: the pad did not reach James)
#   c  = the menu as Tefa has it (Medium). 15 s without, 15 s with our snapshots, 15 s without.
# The two profile files it touches are put back as they were, also when it stops half way.
# NOSTART=1 = the game is up already with those settings.   Never edit this file while it runs: bash reads it as it goes.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; Q="$HERE/../2026-12-26c-breakdown"; P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
O="D:/claude video game stuff/sh2-b210-alone"; CV="$P/sh2vr_devcvars.txt"; NT="$P/sh2vr_notune.txt"
BUDGET="r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget"
probes() { curl -s -m 5 "http://127.0.0.1:8899/api/console/cvar?name=$BUDGET" | grep -oE '"float": ?[0-9.]+'; }
[ -f "$NT" ] && { echo "sh2vr_notune.txt is there already: not ours, stopped"; exit 1; }
cp -p "$CV" "$O/devcvars-kept-garage.txt"; back() { cp -p "$O/devcvars-kept-garage.txt" "$CV"; rm -f "$NT"; }; trap back EXIT
cd "$HERE"; L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
[ "$1" = walk ] && { bash "$Q/quit.sh" | tail -2; python $L/vrbench/vrbench.py start "C:/Steam/steamapps/common/SILENT HILL 2/SHProto/Binaries/Win64/SHProto-Win64-Shipping.exe" 2>&1 | tail -2; }   # before the start, or its stick reaches nobody
TAG=""; ST=20; WA=30; [ "$1" = walk ] && { TAG="-walk"; ST=4; WA=44; }
if [ "$1" = abab ]; then   # walking only, 60 s each, a b a b in one start, VR Bench on; the other settings read before each part
  python $L/vrbench/vrbench.py start "C:/Steam/steamapps/common/SILENT HILL 2/SHProto/Binaries/Win64/SHProto-Win64-Shipping.exe" 2>&1 | tail -1
  PROFILE_SET="Adv_ShadersQuality=2 Adv_ShadowQuality=2" bash "$Q/startsim.sh" road-sawmill-gate 2>&1 | tail -1; sleep 5; J="$O/rows-abab.json"; rm -f "$J"
  for k in 1 2; do
    python rowsread.py "$J"; python garage.py garage-abab-a$k 2 60 | grep label
    echo "test only 2026-12-29" > "$NT"; printf '\n%s 300\n' "$BUDGET" >> "$CV"; sleep 8
    python rowsread.py "$J"; python garage.py garage-abab-b$k 2 60 | grep label
    back; sleep 8
  done
  grep -hE "modeguard: [n0-9]|endwalk: the" "$P/log.txt" | cut -c1-260 | tail -5
  bash "$Q/quit.sh" | tail -2; python $L/vrbench/vrbench.py stop | tail -1; python $L/clash.py take live silent-hill-2-remake-vr | tail -1
  echo "GARAGE abab DONE $(date +%H:%M:%S)"; exit 0
fi
if [ "$1" = long ]; then   # walking, 60 s each, a b by turns five times in one start; the file read once first, so every part has the same picture size (F-760)
  python $L/vrbench/vrbench.py start "C:/Steam/steamapps/common/SILENT HILL 2/SHProto/Binaries/Win64/SHProto-Win64-Shipping.exe" 2>&1 | tail -1
  PROFILE_SET="Adv_ShadersQuality=2 Adv_ShadowQuality=2" bash "$Q/startsim.sh" road-sawmill-gate 2>&1 | tail -1; sleep 12; J="$O/rows-long.json"; rm -f "$J"
  printf '\n# read again\n' >> "$CV"; sleep 5
  for k in 1 2 3 4 5; do
    python rowsread.py "$J"; python garage.py garage-long-a$k 1 60 | grep -E "label|James at"
    echo "test only 2026-12-29" > "$NT"; printf '\n%s 300\n' "$BUDGET" >> "$CV"; sleep 8
    python rowsread.py "$J"; python garage.py garage-long-b$k 1 60 | grep -E "label|James at"
    back; sleep 8
  done
  grep -hE "modeguard: [n0-9]|endwalk: the" "$P/log.txt" | cut -c1-260 | tail -5
  bash "$Q/quit.sh" | tail -2; python $L/vrbench/vrbench.py stop | tail -1; python $L/clash.py take live silent-hill-2-remake-vr | tail -1
  echo "GARAGE long DONE $(date +%H:%M:%S)"; exit 0
fi
if [ "$1" = ab ] || [ "$1" = walk ]; then
  [ -n "${NOSTART:-}" ] || PROFILE_SET="Adv_ShadersQuality=2 Adv_ShadowQuality=2" bash "$Q/startsim.sh" road-sawmill-gate 2>&1 | tail -3; sleep 5
  python garage.py garage$TAG-a $ST $WA
  echo "test only 2026-12-29" > "$NT"; printf '\n%s 300\n' "$BUDGET" >> "$CV"; sleep 8; echo "b: probes $(probes)"
  python garage.py garage$TAG-b $ST $WA; echo "b, at the end: probes $(probes)"
  [ "$1" = walk ] && { back; bash "$Q/quit.sh" | tail -2; python $L/vrbench/vrbench.py stop | tail -1; echo "GARAGE walk DONE $(date +%H:%M:%S)"; exit 0; }
  back; sleep 8; echo "a2: probes $(probes)"
  python garage.py garage$TAG-a2 $ST $WA
else
  bash "$Q/startsim.sh" road-sawmill-gate 2>&1 | tail -1; sleep 5
  python garage.py garage-c burst
fi
grep -hE "modeguard: [n0-9]|endwalk: the|eyeshot: saved" "$P/log.txt" | cut -c1-260 | tail -5
bash "$Q/quit.sh" | tail -2; echo "GARAGE $1 DONE $(date +%H:%M:%S)"
