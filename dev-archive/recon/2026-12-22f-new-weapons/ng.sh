#!/usr/bin/env bash
# ng.sh "<command>" [wait seconds]: hand one command to the second-gun probe (sh2vr_newgun.txt in the profile) and
# print the probe's new log lines (and any fire / ammo lines) written since.
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
n=$(wc -l < "$P/log.txt")
echo "$1" > "$P/sh2vr_newgun.txt"
sleep "${2:-2}"
tail -n +$((n+1)) "$P/log.txt" | grep -E "newgun|fire:|ammo:|refused|Exception" | sed 's/^.*\[sh2vr\] *//' | cut -c1-600
