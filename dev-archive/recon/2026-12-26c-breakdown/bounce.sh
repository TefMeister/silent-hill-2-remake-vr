#!/usr/bin/env bash
# bounce.sh [named save] : the bounce light (Lumen) taken apart: its own parts off or cheaper, one at a time, A/B/A with the
# engine's card timer (breakdown.py). Run with the game closed; leaves the game RUNNING (quit.sh closes it).
# Results: bounce-<save>.tsv. Diagnosis only: nothing here goes into the build before Tefa has worn it.
# [ID SH2-168] [ID SH2-163]   2026-12-27
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
save="${1:-very-beginning-car-park}"; how="${2:-}"   # second word `sim` = the pretend headset
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game is already running: quit.sh first"; exit 1; }
python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
echo "=== $save  $(date +%H:%M:%S)"
python "$DEV/recon/2026-12-22-wirepaint/start.py" $how 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; exit 2; }
echo "window sizes seen in this start (one size = the flip is cured, F-706):"
grep -a "Real backbuffer width" "$P/log.txt" | sed 's/.*width: //' | sort | uniq -c
sleep 25
if tail -c 4000 "$P/log.txt" | grep -a "alive:" | tail -1 | grep -q "headset off"; then echo "  THE HEADSET IS ASLEEP: stopped"; exit 3; fi
python "$HERE/breakdown.py" "$HERE/bounce-$save${how:+-$how}.tsv" \
  "bounce light OFF (the yardstick): r.Lumen.DiffuseIndirect.Allow=0" \
  "detailed tracing off (coarse map only): r.Lumen.TraceMeshSDFs=0" \
  "screen traces off: r.Lumen.ScreenProbeGather.ScreenTraces=0" \
  "close-range shading step off: r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal=0" \
  "scene light refreshed half as often: r.LumenScene.DirectLighting.UpdateFactor=32 r.LumenScene.Radiosity.UpdateFactor=128" \
  "scene light refreshed a quarter as often: r.LumenScene.DirectLighting.UpdateFactor=64 r.LumenScene.Radiosity.UpdateFactor=256" \
  "surface captures 300 -> 60 a frame (this PC's file): r.LumenScene.SurfaceCache.CardCapturesPerFrame=60" \
  "far-light store off: r.Lumen.ScreenProbeGather.RadianceCache=0" \
  "far-light store, a quarter of the probes a frame: r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget=75" \
  "smoothing passes 3 -> 1: r.Lumen.ScreenProbeGather.SpatialFilterNumPasses=1" \
  "probe smoothing over time off: r.Lumen.ScreenProbeGather.TemporalFilterProbes=0" \
  "full-size jitter off: r.Lumen.ScreenProbeGather.FullResolutionJitterWidth=0" \
  "rays per probe 64 -> 16: r.Lumen.ScreenProbeGather.TracingOctahedronResolution=4" \
  "probes half as dense again (32 -> 64): r.Lumen.ScreenProbeGather.DownsampleFactor=64" \
  "extra probes at edges off: r.Lumen.ScreenProbeGather.AdaptiveProbeAllocationFraction=0" \
  "on the card's second queue: r.Lumen.DiffuseIndirect.AsyncCompute=1 r.LumenScene.Lighting.AsyncCompute=1" \
  "trace reach half: r.Lumen.TraceDistanceScale=0.5" \
  "see-through lighting grid off: r.Lumen.TranslucencyVolume.Enable=0" \
  "THE CHEAP SET together: r.Lumen.TraceMeshSDFs=0 r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal=0 r.LumenScene.DirectLighting.UpdateFactor=32 r.LumenScene.Radiosity.UpdateFactor=128 r.Lumen.ScreenProbeGather.SpatialFilterNumPasses=1"
echo "DONE $save $(date +%H:%M:%S); the game is left running"
