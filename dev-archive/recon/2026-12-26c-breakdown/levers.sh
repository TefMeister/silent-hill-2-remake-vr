#!/usr/bin/env bash
# levers.sh [named save] : the candidates for 72 a second, on the PRETEND headset with its picture raised to the real
# headset's pixel count (the injector's OpenXR_ResolutionScale 1.42: 1440 x 1584 -> 2044 x 2249 an eye, 94 % of the real pixels; 1.46 is refused, both eyes side by side may be 4096 wide at most; the real
# one is 2112 x 2304). One fresh start, the off/on list (breakdown.py), then the far store in one frame of N.
# Leaves the game RUNNING (quit.sh closes it). The config.txt edit DID take in every later start (note 2026-12-27 section 11); put config.txt.bak-levers back afterwards.
# [ID SH2-163] [ID SH2-168] [ID SH2-170]   2026-12-27
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
save="${1:-very-beginning-car-park}"
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game is already running: quit.sh first"; exit 1; }
[ -f "$P/config.txt.bak-levers" ] || cp "$P/config.txt" "$P/config.txt.bak-levers"
sed -i 's/^OpenXR_ResolutionScale=.*/OpenXR_ResolutionScale=1.420000/' "$P/config.txt"
grep -n "OpenXR_ResolutionScale" "$P/config.txt"
python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
echo "=== $save  $(date +%H:%M:%S)"
python "$DEV/recon/2026-12-22-wirepaint/start.py" sim 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; exit 2; }
sleep 25
grep -a -i -E "eye texture|render target size|recommended|resolution" "$P/log.txt" | tail -4 | cut -c1-200
python "$HERE/breakdown.py" "$HERE/levers-$save-sim-big.tsv" \
  "inner size 58 -> 54: r.ScreenPercentage=54" \
  "inner size 58 -> 50 (DLSS Performance): r.ScreenPercentage=50" \
  "fog depth layers 96 -> 64: r.VolumetricFog.GridSizeZ=64" \
  "fog depth layers 96 -> 48: r.VolumetricFog.GridSizeZ=48" \
  "fog cells 8 -> 12 pixels: r.VolumetricFog.GridPixelSize=12" \
  "fog cells 8 -> 16 pixels: r.VolumetricFog.GridPixelSize=16" \
  "fog extra samples after a miss 4 -> 1: r.VolumetricFog.HistoryMissSupersampleCount=1" \
  "fog wobble off: r.VolumetricFog.Jitter=0" \
  "contact shadows off: r.ContactShadows=0" \
  "bounce light off (the yardstick): r.Lumen.DiffuseIndirect.Allow=0" \
  "TOGETHER inner 54, fog layers 64: r.ScreenPercentage=54 r.VolumetricFog.GridSizeZ=64" \
  "TOGETHER inner 50, fog layers 64: r.ScreenPercentage=50 r.VolumetricFog.GridSizeZ=64"
for n in 1 2 1 4 1 8 1; do
  echo $n > "$P/sh2vr_farstore.txt"; sleep 7
  printf "far store, one frame of %s: %s | frame %s\n" $n "$(python "$HERE/gputime.py" 8 | tail -1 | cut -c7-20)" "$(grep -a 'alive:' "$P/log.txt" | tail -1 | sed 's/.*frame [0-9]*, \([0-9.]* ms\).*/\1/')"
done
rm -f "$P/sh2vr_farstore.txt"
echo "DONE $save $(date +%H:%M:%S); the game is left running"
