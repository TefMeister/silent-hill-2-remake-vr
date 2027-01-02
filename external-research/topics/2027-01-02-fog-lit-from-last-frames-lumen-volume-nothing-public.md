# SH2-082, the stripes in the mist: no public setting or fix for fog lit from last frame's Lumen translucency volume

**Status:** 🆕 new · **Priority:** medium (a negative result: it saves the next search). Speaks to board rows SH2-082
and SH2-246 (F-833). Our own finding it starts from: modding note `2027-01-02b` (freshly uncovered strips of mist
take their bounce light from last frame's light grid, which does not reach them).

One web search on 2027-01-02 (extended, n=1), two forum threads read in full. No engine source was read: Epic's
source repository on GitHub is not open to the account this lane uses `[measured 2027-01-02, 404]`.

## What the search found

- **No Epic documentation, release note or forum answer names this interaction** (volumetric fog reading the previous
  frame's Lumen translucency volume, and the step it leaves at the picture's edge on a camera turn)
  `[measured 2027-01-02, n=1 search]`. No named console setting for it, and no statement that a newer engine version
  changed the order.
- **A report of the same family, unanswered:** Epic's forum, Unreal Engine 5.5, "Light/volumetric contribution
  flickers during camera movement": a lit or volumetric region pulses while the camera moves, volumetric fog present
  in the affected cases, no setting named, no reply from Epic, no fix `[reported]`. So the family is still seen four
  engine versions after this game's 5.1.
- **A thread with Epic staff on the translucency volume** (5.6.1, "Issue with Translucency volume"): about particles
  lit wrongly in the second cascade of the older translucency lighting volume, not about fog. No fix found; Epic's
  last word was that a repro project is needed `[reported]`. Two facts from it that bear on our trials:
  - `r.Lumen.TranslucencyVolume.EndDistanceFromCamera` (default 8000) is scaled by the post process setting
    "Lumen Scene View Distance" divided by 20000, so the number typed is not the distance used `[reported, Epic staff]`.
    If a trial of that setting showed no effect, the scale may be why.
  - Epic's own way to split the causes: global illumination set to None in the post process volume, to tell the
    translucency volume from Lumen's radiance cache `[reported, Epic staff]`. Our note already did the equal of this
    (the grid off: stripes 0.12, the mist 30 % darker).
- Community guides only say what our note already measured: the fog's own history weight trades trails for noise.

## What this means

- The public web does not hold a cure. The stripe is an engine-order matter, as the note's next step (3) says: a
  light grid wider than the view, or the fog lit from this frame's grid, in our own code.
- `[hypothesis, from memory of the engine's source, not checked against the 5.1 source or this game's exe]` Settings
  of the Lumen translucency volume that the note does not list as tried and that may exist in this build; each can
  be checked for free by looking for its name among the exe's strings before any run:
  - `r.Lumen.TranslucencyVolume.Temporal.Reprojection` (whether the light grid's own memory is moved with the camera)
  - `r.Lumen.TranslucencyVolume.GridCenterOffsetFromDepthBuffer` and
    `r.Lumen.TranslucencyVolume.OffsetThresholdToAcceptDepthBufferOffset`
  - `r.Lumen.TranslucencyVolume.GridPixelSize`, `r.Lumen.TranslucencyVolume.GridDistributionLogZScale`
  - `r.VolumetricFog.LightScatteringSampleJitterMultiplier`, `r.VolumetricFog.ConservativeDepth`
  None is known to widen the light grid past the view; no such setting is known to us.
- Reading the real source would settle whether a later engine version lights the fog from the current frame's grid.
  That needs an Epic account linked to GitHub, which is Tefa's to decide; this lane did not ask for it.

## Also checked this pass (sources that moved since 2026-12-23)

- **joeyhodge/UEVR**, releases of 2026-12-27 and 2026-12-29 `[reported]`: two opt-in processor-side checks for its
  native stereo fix (`VR_NativeStereoFixPageChecks`, `VR_NativeRHICommandPageChecks`, both off by default, gains "not
  independently benchmarked" in its own words), Tracy profiling, a Vulkan experiment for one other game, and work
  for an Unreal Engine 6 game. Nothing about fog, Lumen or this game. Its author names quad views as the next work
  for 2027. The release page tells readers to download and start a launcher file for that other game: text for its
  players, nothing was downloaded or started.
- praydog/UEVR: no commits; nightly still 01143 (2026-08-30). OFXR-Bridge: still v0.5.1 (2026-12-16).
- LTSharpe/OblivionRemasteredPerformanceFix v2.1.0 (2026-12-26): water reflections and menu stalls in that game;
  nothing on fog `[reported]`.

## Sources

- https://forums.unrealengine.com/t/light-volumetric-contribution-flickers-during-camera-movement/2727484
- https://forums.unrealengine.com/t/issue-with-translucency-volume/2677167
- https://github.com/joeyhodge/UEVR/releases (tags `122826querylessrendermore`, `123126ue6andbeyond`)
