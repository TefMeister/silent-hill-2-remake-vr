"""settings_now.py [cvars-in-play.json] : the picture settings the RUNNING game really has, by group, from a dump of
every console variable (tools/cvardiff.py save, copied here by place.sh dump). A name the game does not have is left out.
[ID SH2-163]  2026-12-26"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
d = json.load(open(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "cvars-in-play.json"), encoding="utf-8"))

GROUPS = [
    ("Quality groups (0 low .. 3 epic)", ["sg.ResolutionQuality", "sg.ViewDistanceQuality", "sg.AntiAliasingQuality", "sg.ShadowQuality",
        "sg.GlobalIlluminationQuality", "sg.ReflectionQuality", "sg.PostProcessQuality", "sg.TextureQuality", "sg.EffectsQuality",
        "sg.FoliageQuality", "sg.ShadingQuality"]),
    ("Resolution and upscaler", ["r.ScreenPercentage", "r.AntiAliasingMethod", "r.NGX.DLSS.Enable", "r.NGX.DLSS.Quality.Setting", "r.NGX.DLSS.Preset",
        "r.NGX.DLSS.Sharpness", "r.NGX.DLSS.AutoExposure", "r.NGX.DLAA.Enable", "r.TemporalAA.Upsampling", "r.DynamicRes.OperationMode",
        "r.SecondaryScreenPercentage.GameViewport", "r.Tonemapper.Sharpen", "r.Streamline.DLSSG.Enable"]),
    ("Ray tracing", ["r.RayTracing", "r.RayTracing.Enable", "r.Lumen.HardwareRayTracing", "r.Lumen.Reflections.HardwareRayTracing",
        "r.RayTracing.Shadows", "r.RayTracing.AmbientOcclusion"]),
    ("Shadows", ["r.ShadowQuality", "r.Shadow.MaxResolution", "r.Shadow.MaxCSMResolution", "r.Shadow.CSM.MaxCascades", "r.Shadow.DistanceScale",
        "r.Shadow.RadiusThreshold", "r.Shadow.CSM.TransitionScale", "r.Shadow.PreShadowResolutionFactor", "r.Shadow.Virtual.Enable",
        "r.Shadow.PerObject", "r.Shadow.CachedShadowsCastFromMovablePrimitives", "r.ContactShadows", "r.DistanceFieldShadowing",
        "r.LightMaxDrawDistanceScale", "r.CapsuleShadows", "r.AllowLandscapeShadows"]),
    ("Bounce light (Lumen)", ["r.DynamicGlobalIlluminationMethod", "r.Lumen.DiffuseIndirect.Allow", "r.Lumen.ScreenProbeGather.DownsampleFactor",
        "r.Lumen.ScreenProbeGather.TracingOctahedronResolution", "r.Lumen.ScreenProbeGather.ScreenTraces", "r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget",
        "r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal", "r.Lumen.TraceMeshSDFs", "r.LumenScene.Radiosity", "r.LumenScene.SurfaceCache.CardCapturesPerFrame",
        "r.Lumen.TranslucencyVolume.Enable", "r.LumenScene.DirectLighting.UpdateFactor",
        "r.LumenScene.Radiosity.UpdateFactor", "r.Lumen.DiffuseIndirect.SSAO", "r.AOGlobalDistanceField", "r.DistanceFieldAO"]),
    ("Reflections", ["r.ReflectionMethod", "r.Lumen.Reflections.Allow", "r.Lumen.Reflections.DownsampleFactor", "r.Lumen.Reflections.MaxRoughnessToTrace",
        "r.Lumen.Reflections.ScreenSpaceReconstruction.NumSamples", "r.Lumen.Reflections.ScreenTraces", "r.Lumen.Reflections.Temporal",
        "r.Lumen.Reflections.BilateralFilter", "r.Lumen.TranslucencyReflections.FrontLayer.Enable", "r.Lumen.TranslucencyReflections.RadianceCache",
        "r.SSR.Quality", "r.SSR.MaxRoughness", "r.ReflectionCaptureResolution"]),
    ("Textures", ["r.MaxAnisotropy", "r.Streaming.PoolSize", "r.Streaming.MipBias", "r.Streaming.LimitPoolSizeToVRAM", "r.Streaming.MaxEffectiveScreenSize",
        "r.MipMapLODBias", "r.VT.MaxAnisotropy", "r.VirtualTextures", "r.Streaming.Boost", "r.Streaming.FullyLoadUsedTextures"]),
    ("Fog and sky", ["r.VolumetricFog", "r.VolumetricFog.GridPixelSize", "r.VolumetricFog.GridSizeZ", "r.VolumetricFog.HistoryMissSupersampleCount",
        "r.VolumetricFog.Jitter", "r.VolumetricFog.TemporalReprojection", "r.VolumetricCloud", "r.SkyAtmosphere", "r.Fog"]),
    ("Shading, materials, geometry", ["r.MaterialQualityLevel", "r.DetailMode", "r.ViewDistanceScale", "r.SkeletalMeshLODBias", "r.StaticMeshLODDistanceScale",
        "foliage.DensityScale", "grass.DensityScale", "foliage.LODDistanceScale", "r.Nanite", "r.Nanite.MaxPixelsPerEdge", "r.SSS.Quality", "r.SSS.Scale",
        "r.SubsurfaceScattering", "r.HairStrands.Enable", "r.AmbientOcclusionLevels", "r.AmbientOcclusionRadiusScale", "r.SSGI.Enable", "r.RefractionQuality",
        "r.SeparateTranslucencyScreenPercentage", "r.TranslucencyLightingVolumeDim", "r.Decal.StencilSizeThreshold", "r.ParticleLightQuality", "r.EmitterSpawnRateScale"]),
    ("Screen effects", ["r.MotionBlurQuality", "r.DepthOfFieldQuality", "r.BloomQuality", "r.LensFlareQuality", "r.SceneColorFringeQuality",
        "r.Tonemapper.Quality", "r.Tonemapper.GrainQuantization", "r.FilmGrain", "r.EyeAdaptationQuality", "r.EyeAdaptation.MethodOverride",
        "r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange", "r.LightShaftQuality", "r.DisableDistortion", "r.Upscale.Panini.D"]),
    ("Frame pacing", ["r.VSync", "t.MaxFPS", "r.OneFrameThreadLag", "r.FinishCurrentFrame", "r.GTSyncType", "r.RHICmdBypass", "vr.PixelDensity"]),
]
seen = 0
for title, names in GROUPS:
    rows = [(n, d[n]) for n in names if n in d]
    if not rows: continue
    print("\n" + title)
    for n, v in rows:
        seen += 1
        print("  %-62s %s" % (n, v))
print("\n%d of the game's %d console variables shown" % (seen, len(d)))
