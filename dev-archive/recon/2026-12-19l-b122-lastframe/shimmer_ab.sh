#!/bin/bash
# shimmer_ab.sh TAG "cvar value" ["cvar value" ...]: adds the lines to sh2vr_devcvars.txt (live), measures, puts the
# file back from the backup taken first. Each line's game default must be restored by hand if the mod cannot undo it:
# the devcvars reader only applies what is written, so a reset line is appended after (RESET_<n> env lines).
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
B="$P/sh2vr_devcvars.txt.bak-2026-12-19l-before-shimmer-ab"
H="$(dirname "$0")"
tag=$1; shift
cp "$B" "$P/sh2vr_devcvars.txt"
for l in "$@"; do printf '\n%s\n' "$l" >> "$P/sh2vr_devcvars.txt"; done
sleep 7
grep "devcvars:" "$P/log.txt" | tail -$(( $# + 1 )) | sed 's/.*devcvars: //'
python "$H/shimmer.py" "$tag" 12
