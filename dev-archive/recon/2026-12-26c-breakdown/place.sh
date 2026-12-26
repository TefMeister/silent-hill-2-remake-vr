#!/usr/bin/env bash
# place.sh <named save> [dump] : one fresh start on the REAL headset on the desk, standing where the save puts James:
# (with `dump`: every console variable saved for settings_now.py), who holds the frame (threads_real.py), then the whole
# list of the picture's parts off and on (breakdown.py). Results: breakdown-<save>.tsv beside this file.
# Run with the game closed; leaves the game RUNNING on that save (quit.sh closes it and puts the saves back).
# [ID SH2-163]   2026-12-26
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; DEV="$HERE/../.."
P="$APPDATA/UnrealVRMod/SHProto-Win64-Shipping"
save="$1"
tasklist | grep -qi "SHProto-Win64-Shipping" && { echo "the game is already running: quit.sh first"; exit 1; }
python "$DEV/tools/saveswap.py" start "$save" 2>&1 | tail -1
rm -f "$P/sh2vr_hitchlog.txt"
python "$DEV/tools/sim/frontback.py" 200 >/dev/null 2>&1 &
echo "=== $save  $(date +%H:%M:%S)"
python "$DEV/recon/2026-12-22-wirepaint/start.py" 2>&1 | grep -E "IN PLAY|FAILED|NOT IN PLAY|HEADSET"
tasklist | grep -qi "SHProto-Win64-Shipping" || { echo "  THE GAME IS GONE"; exit 2; }
sleep 25
if tail -c 4000 "$P/log.txt" | grep -a "alive:" | tail -1 | grep -q "headset off"; then echo "  THE HEADSET IS ASLEEP: stopped"; exit 3; fi
[ "${2:-}" = dump ] && { python "$DEV/tools/cvardiff.py" save breakdown 2>&1 | tail -1; cp "$(python -c 'import tempfile,os;print(os.path.join(tempfile.gettempdir(),"sh2-cvars-breakdown.json"))')" "$HERE/cvars-in-play.json"; }
python "$DEV/tools/optimiser/threads_real.py" 15 6 | tee "$HERE/threads-$save.txt"
python "$HERE/breakdown.py" "$HERE/breakdown-$save.tsv" \
  "bounce light off: r.Lumen.DiffuseIndirect.Allow=0" \
  "reflections off: r.Lumen.Reflections.Allow=0" \
  "all shadows off: r.ShadowQuality=0" \
  "fog off: r.VolumetricFog=0" \
  "see-through lighting grid off: r.Lumen.TranslucencyVolume.Enable=0" \
  "ambient occlusion off: r.AmbientOcclusionLevels=0" \
  "contact shadows off: r.ContactShadows=0" \
  "grass and foliage off: grass.DensityScale=0 foliage.DensityScale=0" \
  "clouds and sky off: r.VolumetricCloud=0 r.SkyAtmosphere=0" \
  "hair strands off: r.HairStrands.Enable=0" \
  "skin scattering off: r.SSS.Quality=0 r.SubsurfaceScattering=0" \
  "bloom off: r.BloomQuality=0" \
  "lens flare, depth of field, sharpen off: r.LensFlareQuality=0 r.DepthOfFieldQuality=0 r.Tonemapper.Sharpen=0" \
  "see-through surfaces half size: r.SeparateTranslucencyScreenPercentage=50" \
  "texture filtering 16 -> 4: r.MaxAnisotropy=4" \
  "Nanite coarser: r.Nanite.MaxPixelsPerEdge=4" \
  "view distance 2 -> 1 (this PC's file): r.ViewDistanceScale=1" \
  "light reach 3 -> 1 (this PC's file): r.LightMaxDrawDistanceScale=1" \
  "inner size 58 -> 50: r.ScreenPercentage=50" \
  "inner size 58 -> 67 (DLSS Quality): r.ScreenPercentage=67" \
  "OUR saving undone, reflections as the game: r.Lumen.Reflections.DownsampleFactor=1 r.Lumen.Reflections.ScreenSpaceReconstruction.NumSamples=5 r.Lumen.Reflections.MaxRoughnessToTrace=0.4" \
  "OUR saving undone, bounce grid as the game: r.Lumen.ScreenProbeGather.DownsampleFactor=16" \
  "OUR saving undone, distance-field shading on: r.DistanceFieldAO=1" \
  "ALL the big parts off together: r.Lumen.DiffuseIndirect.Allow=0 r.Lumen.Reflections.Allow=0 r.ShadowQuality=0 r.VolumetricFog=0 r.AmbientOcclusionLevels=0 r.Lumen.TranslucencyVolume.Enable=0"
grep -a "alive:" "$P/log.txt" | tail -1 | cut -c60-140
grep -a "cost: ours" "$P/log.txt" | tail -1 | cut -c40-330
echo "DONE $save $(date +%H:%M:%S); the game is left running"
