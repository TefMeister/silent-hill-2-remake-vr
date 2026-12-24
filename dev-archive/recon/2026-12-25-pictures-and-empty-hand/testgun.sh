#!/usr/bin/env bash
# testgun.sh in|out : the tommy gun with a picture and bumps in the profile, game CLOSED (SH2-107, 2026-12-25). `in` copies the profile's
# own gun files and the new guns' rounds away first; `out` puts them back and proves it by hash. The meshes (with their picture layout)
# come from $2 (a folder holding sh2vr_newgun_tommy/ and sh2vr_newgun_tommy_parts.txt).
set -eu
P="$(cygpath -u "$APPDATA")/UnrealVRMod/SHProto-Win64-Shipping"; K="$P/../sh2vr-testgun-kept"
tasklist | grep -qi SHProto-Win64-Shipping && { echo "the game is running: nothing done"; exit 1; }
hashes() { (cd "$1" && find sh2vr_newgun_tommy sh2vr_newgun_tommy_parts.txt sh2vr_newgun_state.txt -type f -print0 | sort -z | xargs -0 sha256sum); }
case "${1:-}" in
in) [ -e "$K" ] && { echo "a test gun is in already ($K)"; exit 1; }
    mkdir "$K"; cp -a "$P/sh2vr_newgun_tommy" "$P/sh2vr_newgun_tommy_parts.txt" "$P/sh2vr_newgun_state.txt" "$K/"; hashes "$K" > "$K/hashes.txt"
    cp -a "$2/sh2vr_newgun_tommy/." "$P/sh2vr_newgun_tommy/"; cp "$2/sh2vr_newgun_tommy_parts.txt" "$P/"; echo "test gun in";;
out) [ -e "$K" ] || { echo "no test gun in"; exit 1; }
    mkdir -p "$K/was"; mv "$P/sh2vr_newgun_tommy" "$K/was/"; cp -a "$K/sh2vr_newgun_tommy" "$P/"; cp -a "$K/sh2vr_newgun_tommy_parts.txt" "$K/sh2vr_newgun_state.txt" "$P/"
    if diff <(hashes "$P") "$K/hashes.txt" >/dev/null; then echo "put back, same by hash"; mv "$K" "$P/../sh2vr-testgun-done-$(date +%m%d-%H%M)"; else echo "NOT the same: look at $K"; exit 1; fi;;
*) echo "in <folder> | out";;
esac
