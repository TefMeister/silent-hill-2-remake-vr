#!/usr/bin/env bash
# steps.sh [named save] [sim] : the card's frame STEP BY STEP, with names. Needs b200 or later installed (the plugin's
# gputimer). One fresh start, standing where the save puts James: the engine's whole-frame card time (gputime.py), then
# the timer's table as it is and with each part switched off (steps.py): the rows that vanish are that part.
# Results: steps-<save>[-sim]/ beside this file. Run with the game closed; leaves the game RUNNING (quit.sh closes it).
# [ID SH2-163] [ID SH2-168]   2026-12-27
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
save="${1:-very-beginning-car-park}"; how="${2:-}"
OUT="$HERE/steps-$save${how:+-$how}"
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game is already running: quit.sh first"; exit 1; }
python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
echo "=== $save  $(date +%H:%M:%S)"
python "$DEV/recon/2026-12-22-wirepaint/start.py" $how 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; exit 2; }
sleep 25
if tail -c 4000 "$P/log.txt" | grep -a "alive:" | tail -1 | grep -q "headset off"; then echo "  THE HEADSET IS ASLEEP: stopped"; exit 3; fi
mkdir -p "$OUT"
echo "before the timer is on:"; python "$HERE/gputime.py" 6 | tail -1
touch "$P/sh2vr_gputimer.txt"; sleep 8
grep -a "gputimer:" "$P/log.txt" | tail -2 | cut -c40-400
echo "with the timer on (what the timing itself costs):"; python "$HERE/gputime.py" 6 | tail -1
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE after the timer came on"; exit 4; }
python "$HERE/steps.py" "$OUT" \
  "bounce light off: r.Lumen.DiffuseIndirect.Allow=0" \
  "reflections off: r.Lumen.Reflections.Allow=0" \
  "all shadows off: r.ShadowQuality=0" \
  "fog off: r.VolumetricFog=0" \
  "see-through lighting grid off: r.Lumen.TranslucencyVolume.Enable=0" \
  "ambient occlusion off: r.AmbientOcclusionLevels=0" \
  "bloom off: r.BloomQuality=0" \
  "inner size 58 to 50: r.ScreenPercentage=50" \
  "bounce close-range shading step off: r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal=0" \
  "bounce far-light store off: r.Lumen.ScreenProbeGather.RadianceCache=0" \
  "bounce screen traces off: r.Lumen.ScreenProbeGather.ScreenTraces=0" \
  "bounce detailed tracing off: r.Lumen.TraceMeshSDFs=0" \
  "bounce blend over time off: r.Lumen.ScreenProbeGather.Temporal=0" \
  "bounce probe smoothing off: r.Lumen.ScreenProbeGather.SpatialFilterProbes=0" \
  "scene light bounces off: r.LumenScene.Radiosity=0" \
  "scene light refreshed a quarter as often: r.LumenScene.DirectLighting.UpdateFactor=64 r.LumenScene.Radiosity.UpdateFactor=256" \
  "contact shadows off: r.ContactShadows=0" \
  "clouds and sky off: r.VolumetricCloud=0 r.SkyAtmosphere=0"
rm -f "$P/sh2vr_gputimer.txt"
grep -a "alive:" "$P/log.txt" | tail -1 | cut -c60-140
echo "DONE $save $(date +%H:%M:%S); the game is left running"
