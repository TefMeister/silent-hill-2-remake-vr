# Reader, 2026-12-10 (2): which lamp fields say "drawn this frame", and the per-lamp moving-shadow switch

Follows `2026-12-10-reader-lamp-shadows.md`. Static only: the exe searched with `strs.py` and a new read-only script
that follows Unreal's own function tables in the exe to the parameter names (staging copy, not in the repo). Coordinator's live
facts taken as given (b080: 570 lamps within 40 m, ALL Movable, 153 casting shadows), so the baked-shadow caution is void.
Tags: `[measured]` = found in the exe today; `[reported]` = my memory of UE 5.1 source (UEVR's cache also says 5.1).

## 1. The per-lamp moving-things switch `[measured]`
- UFUNCTION `SetForceCachedShadowsForMovablePrimitives`, ONE parameter named `bNewValue` (bool). Call:
  `ue::call(comp, L"SetForceCachedShadowsForMovablePrimitives", {true})`.
- The field it sets: `bForceCachedShadowsForMovablePrimitives` (name present); on `ULightComponent` `[reported]`.
  Read it with the same `get_bool` helper as `shadows.cpp` (FBoolProperty, it is a bitfield).
- Same check for SetCastShadows: one param `bNewValue` `[measured]`. Also there: `SetIntensity(NewIntensity)`,
  `SetVolumetricScatteringIntensity(NewIntensity)`, `SetAttenuationRadius(NewRadius)`, `SetVisibility(bNewVisibility,
  bPropagateToChildren)`, `IsVisible()` / `IsLevelVisible()` / `IsLevelLoaded()` return-only `[measured]`.

## 2. Is the lamp drawn this frame? The engine's own test, in order `[reported]`
When a lamp is registered, it is put in the renderer's scene only if `bAffectsWorld` AND the component is visible and
not hidden AND the owner is not hidden AND `Intensity > 0`; otherwise it goes in as an "invisible light". Then each frame the
renderer drops it if it is beyond `MaxDrawDistance x r.LightMaxDrawDistanceScale` (+ `MaxDistanceFadeRange`; 0 = no
limit) or if its sphere (position, `AttenuationRadius`) is outside the view. Lamps are NOT hidden-behind-wall tested.
A shadowed lamp makes its shadow pass only when it passed all that.

| test | exact name in exe `[measured]` | on `[reported]` | cheapest read |
|---|---|---|---|
| affects world | `bAffectsWorld` | ULightComponentBase, bitfield | FBoolProperty, offset+mask cached once |
| visible | `bVisible` | USceneComponent, bitfield | same |
| hidden in game | `bHiddenInGame` | USceneComponent, bitfield | same |
| owner hidden | `bHidden` | AActor, bitfield; owner = `comp->get_outer()` | same, on the outer |
| brightness | `Intensity` (units: `IntensityUnits`, irrelevant for > 0) | ULightComponentBase, float | `get_property_data<float>` or cached offset |
| reach | `AttenuationRadius` | ULocalLightComponent, float | same |
| distance cut | `MaxDrawDistance`, `MaxDistanceFadeRange` | ULightComponent, float | same; times our scale 3 |
| position | `K2_GetComponentLocation` (UFUNCTION) | USceneComponent | `ue::call_ret`, as shadowlamps.cpp does; the slowest read, once a second is fine |
| level shown | `bIsVisible` (present; whether it is a UPROPERTY on ULevel `[reported, unsure]`), `OwningWorld` | ULevel = the actor's outer | `find_property` once; if null, skip: a hidden streamed level unregisters its lamps anyway |
| registered / in scene | no reflected name: `IsRegistered` is NOT in the exe as a name `[measured]`; `bRegistered` and the scene proxy are plain C++ | UActorComponent / ULightComponent | not readable by reflection; use "level shown" + the flags above |
| ignore | `WasRecentlyRendered` (AActor; a lamp has no mesh of its own, so it says nothing about the light), `bIsActive` (ticking, not drawing) | | |

- Cheapest overall: look each `FProperty` up ONCE per class (`get_class()->find_property(...)`, keep offset or the
  FBoolProperty pointer) and read raw per lamp; `get_property_data` / `get_bool_property` walk the class by name on
  every call. Frustum test needs the camera's position and facing.
- Count to expect: shadow work only for lamps that pass `bAffectsWorld`, visible, not hidden, `Intensity > 0`, within
  distance AND in view. Of the 153 shadow casters near James, only the in-view ones cost a shadow pass this frame.
