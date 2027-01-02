// stripfill.h -- A CURE TO TRY (2027-01-02, b271, row SH2-082): THE STRIP OF MIST A HEAD TURN UNCOVERS IS FILLED FROM
// ITS INNER NEIGHBOUR. OFF unless asked: with no switch file not one byte of the game is touched and no pass is added.
//
// Why (notes 2027-01-02b section 10 and 2027-01-02c): on the wide road the upright stripes in the mist are born in the
// strip a turn has just uncovered, one level for the strip's whole width, a different one each frame; the fog's memory
// then carries each for about nine frames while it slides across. Settings are exhausted (the cure of b270 takes off
// less than half there). The strip has no memory of its own, so it shows one raw, unblended frame of light.
//
// What: in the frame, right after the game has lit the fog and before anything reads the result, the columns (and
// rows) this frame's turn uncovered are overwritten with the first column (row) that WAS in last frame's view. No step
// is born at the strip's inner edge; the strip then drifts to its true level through the fog's own memory.
//   "fog 1"  the fog's light picture (VolumetricFog.LightScattering): after the lighting pass, before the final
//            integration reads it; the same picture is what the fog keeps as next frame's memory.
//   "grid 1" the mist light grid's two time-blended pictures (Lumen.TranslucencyVolume.SHLightingNewHistory0, both):
//            after the pass that writes them; the fog is lit from the grid later in the same frame, and the grid
//            keeps them as its own memory. (In the frame's picture list the grid is made BEFORE the fog. Which of
//            the grid's pictures the fog's shader reads could not be read from the program file.)
//
// Which step runs last: for "fog", ours, over the game's lighting pass and before both of its readers; for "grid", the
// game's fog lighting, reading what we filled. Each proves itself: the log's counts (strips found, fills added, fills
// done, columns and rows written), and two test views that need no turn:
//   test 1 = a strip an eighth of the picture wide at the RIGHT edge is filled in every frame (a smeared band there:
//            the fill reaches the picture that is shown, and on the side we think)
//   test 2 = the same strip in one call out of 64 only: if our fill is in the fog's memory the band FADES over the
//            following frames instead of being gone in one.
//
// How it reaches the GPU (three threads, the way wirepaint does it):
//   game thread   tick(): the switch file; the two calls written or put back.
//   render thread the two stand-ins: the view's turn since last frame (stripfill_math.h), a tiny marker picture, and
//                 two of the engine's own copy passes: one cell of the picture into the marker, one cell back.
//   RHI thread    on_copy(), from deband's stand-in for CopyTextureRegion: the copy INTO the marker hands us the
//                 engine's picture in a state a copy may read: the source column and row go into two small pictures
//                 of ours. The copy FROM the marker hands it to us in a state a copy may write: the strip's columns
//                 and rows are written from ours. No state of an engine picture is changed or guessed by us, and no
//                 shader of ours runs: copies only.
//
// ASK: sh2vr_stripfill.txt in the profile = on, looked at twice a second, live. Words, all optional:
//   fog 1 | grid 0 | pad 1 (cells a strip is widened by) | max 0.34 (a wider strip is a cut: left alone) | test 0..2
// No file = both calls put back as they were.
#pragma once

struct ID3D12GraphicsCommandList; struct D3D12_TEXTURE_COPY_LOCATION; struct D3D12_BOX;

namespace sh2vr::stripfill {

void tick(float delta);     // game thread
bool wanted();              // the switch file is in the profile (deband: stand in the copies)
// RHI thread, from deband's stand-in: true = the copy was ours and is dealt with (the caller makes no copy)
using CopyFn = void (__stdcall*)(ID3D12GraphicsCommandList*, const D3D12_TEXTURE_COPY_LOCATION*, unsigned, unsigned, unsigned, const D3D12_TEXTURE_COPY_LOCATION*, const D3D12_BOX*);
bool on_copy(ID3D12GraphicsCommandList* list, const D3D12_TEXTURE_COPY_LOCATION* dst, unsigned dst_x, const D3D12_TEXTURE_COPY_LOCATION* src, const D3D12_BOX* box, CopyFn real);

} // namespace sh2vr::stripfill
