#!/usr/bin/env bash
# install-tommy.sh: the stand-in tommy gun's look into the game's profile (the pistol's frame: no turn, no shift).
HERE="$(cd "$(dirname "$0")" && pwd)"; P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
mkdir -p "$P/sh2vr_newgun_tommy" && cp "$HERE/tommy/sh2vr_newgun_tommy/"*.obj "$P/sh2vr_newgun_tommy/" && cp "$HERE/tommy/sh2vr_newgun_tommy_parts.txt" "$P/"
echo "the tommy gun's look is in the profile: $(ls "$P/sh2vr_newgun_tommy" | wc -l) part file(s)"
