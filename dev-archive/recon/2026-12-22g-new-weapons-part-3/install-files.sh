#!/usr/bin/env bash
# install-files.sh [shapes]: the revolver's look into the game's profile (the plugin reads it at every draw and at `look`).
#   no word   the stand-in from MESH FILES: sh2vr_newgun_parts.txt + the folder sh2vr_newgun/ (seven OBJ parts)
#   shapes    back to part 2's look from the engine's basic shapes (recon/2026-12-22f-new-weapons/revolver-parts.txt)
# The parts file that was there is kept beside it once as sh2vr_newgun_parts.before-b172.txt.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
[ -d "$P" ] || { echo "no profile at $P"; exit 1; }
[ -f "$P/sh2vr_newgun_parts.txt" ] && [ ! -f "$P/sh2vr_newgun_parts.before-b172.txt" ] && cp -p "$P/sh2vr_newgun_parts.txt" "$P/sh2vr_newgun_parts.before-b172.txt"
if [ "${1:-}" = "shapes" ]; then
    cp "$HERE/../2026-12-22f-new-weapons/revolver-parts.txt" "$P/sh2vr_newgun_parts.txt"
    echo "the look from basic shapes is in the profile"
else
    mkdir -p "$P/sh2vr_newgun"
    cp "$HERE/revolver/sh2vr_newgun/"*.obj "$P/sh2vr_newgun/"
    cp "$HERE/revolver/sh2vr_newgun_parts.txt" "$P/sh2vr_newgun_parts.txt"
    echo "the look from mesh files is in the profile: $(ls "$P/sh2vr_newgun" | wc -l) part file(s)"
fi
