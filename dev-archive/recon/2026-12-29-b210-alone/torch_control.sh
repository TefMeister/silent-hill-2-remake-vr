#!/usr/bin/env bash
# torch_control.sh <build> : the flashlight test on an older build, as the control: close the game, put that build in, start at the
# prison gun room, record 8 switches, close, put b211 back. [ID SH2-183]   2026-12-29
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; Q="$HERE/../2026-12-26c-breakdown"; L=~/github-backups/_lanes-next-wt/plugins/lanes/tools
bash "$Q/quit.sh" | tail -2
python $L/builds.py restore silent-hill-2-remake-vr "$1" --yes --why "control for SH2-183: is the flashlight's flash seen by this check on the build it was reported on; b211 goes back right after" 2>&1 | grep "done:"
bash "$Q/startsim.sh" prison-gun-room-b 2>&1 | tail -1
sleep 6; cd "$HERE"
python $L/obs-rec.py start SHProto-Win64-Shipping.exe "b$1-torch" --game silent-hill-2-remake-vr --fps 60 2>&1 | tail -1
sleep 2; python torchtest.py 8 f; python $L/obs-rec.py stop 2>&1 | grep "b$1-torch"
bash "$Q/quit.sh" | tail -2
python $L/builds.py restore silent-hill-2-remake-vr 211 --yes --why "the control is over" 2>&1 | grep "done:"
echo "CONTROL DONE $(date +%H:%M:%S)"
