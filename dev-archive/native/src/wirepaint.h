// wirepaint.h -- THE POWER LINES PAINTED INTO THE REFLECTION'S RAYS (row SH2-065; 2026-12-22, Fable).
// Tefa 2026-12-21, after the hidden bars (wirestandin) turned into dashed ovals and blocks on the real headset: thin
// bars are out, "the steady wire reflection goes to our own drawing step". Design and every address:
// modding-notes/2026-12-22-the-wire-painting-step-designed-paint-into-the-reflection-rays.md.
//
// What it does. The Lumen reflections function (exe + 0x3504590, once per eye) shoots one ray per half-size pixel and
// keeps per pixel: the ray's direction, the road point's depth, what the ray saw (TraceRadiance) and how far it went
// (TraceHit). Between the trace and the engine's resolve step, a compute pass of ours asks for each pixel's ray how
// close it passes to each power line near James (the wires as hanging spans from sh2vr_wirespans.txt, made on this PC
// from the user's own game files by dev-archive/tools/wiremesh: wirefit.py --spans) and darkens TraceRadiance by the
// share of the pixel the wire covers. The engine's own resolve, time blend, smoothing and DLSS then treat the wire as
// part of the reflection: the puddle's roughness and ripples blur it by themselves, both eyes agree, nothing depends
// on what is on screen.
//
// Which step runs last: the engine's resolve, time blend and bilateral filter, all after ours. Ours only changes
// their input. It proves itself by test views (the switch file's "test N" line) before any wire is judged:
//   1 = every traced pixel tinted red (the pass reaches the picture, and where)
//   2 = bands every 2 m of the road point's depth (the depth picture is what we think)
//   3 = the ray's direction as colour (the ray picture is what we think)
//   4 = two fat 80 m wires crossed 4 m over James, no table needed (the geometry lines up)
//   5 = bands of the road point's height; 6 = a 1 m chequer on the ground; 7 = bands of the ray's own reach
//
// How it reaches the GPU (three threads):
//   game thread   tick(): the switch file, the spans table, the loaded cable meshes, the spans near James into a buffer.
//   render thread on_make(): called by reflwipe's stand-in at the making of the five reflection pictures. At the last
//                 one (the resolved picture: the trace passes are added, the resolve pass is not yet) four tiny marker
//                 pictures are made and eight of the engine's own copy passes added: one pixel of each trace picture
//                 into its marker, one pixel of each marker back. The view's numbers go into a slot whose number rides
//                 in the last copy's from-position.
//   RHI thread    on_copy(): called by deband's stand-in for CopyTextureRegion. A copy INTO a marker hands us the
//                 engine's real picture in a state a copy may read: all of it is copied into a picture of ours. The
//                 copy FROM the radiance marker hands us TraceRadiance in a state a copy may write: our compute pass
//                 runs there and its result is copied over it. No state of an engine picture is ever changed or
//                 guessed by us; the list's own compute state is put back by gpustate.
//
// ASK: sh2vr_wirepaint.txt in the profile = on (and reflwipe at level 1 or more, its default). Lines, all optional:
//   dark 0.9 | radius 1.2 (cm) | fog 60 (m) | range 80 (m) | test 0..4 | rel 1 (0 = the pictures' pixels are the whole
//   buffer's, not the view's) | hit 0 (1 = ignore the ray's own hit distance) |
//   sharp 1 (0..1: the ray pulled onto a level mirror's direction where it lies within `within 35` degrees of it; 0 = the
//   engine's own random ray, which smears a thin wire over the wet road's whole shine) |
//   depth 0 (1 = read the depth picture as the device's z; 2026-12-22, read back live: it holds cm) | probe N (a new N =
//   a grid of pixels of the four pictures written to the log)
// No file = not one byte more of the game is touched and no pass is added.
#pragma once

#include <cstdint>

struct ID3D12GraphicsCommandList; struct ID3D12Resource; struct D3D12_TEXTURE_COPY_LOCATION; struct D3D12_BOX;

namespace sh2vr::wirepaint {

void tick(float delta);     // game thread
void on_present();          // the presenting thread: the list stand-ins go in once the switch file is there
bool wanted();              // the switch file is in the profile (reflwipe: stand in the two extra making calls; deband: stand in the copies)
bool keeps_as_is(const wchar_t* name);   // reflwipe: this picture is only noted for us: no drawable bit, no wipe
// render thread, from reflwipe's stand-in: a reflection picture was just made. view = the reflections function's r13, frame = its rbp
void on_make(void* builder, const uint64_t* description, const wchar_t* name, void* picture, void* view, void* frame);
// RHI thread, from deband's stand-in: true = the copy was ours and is dealt with (the caller makes no copy)
using CopyFn = void (__stdcall*)(ID3D12GraphicsCommandList*, const D3D12_TEXTURE_COPY_LOCATION*, unsigned, unsigned, unsigned, const D3D12_TEXTURE_COPY_LOCATION*, const D3D12_BOX*);
bool on_copy(ID3D12GraphicsCommandList* list, const D3D12_TEXTURE_COPY_LOCATION* dst, const D3D12_TEXTURE_COPY_LOCATION* src, const D3D12_BOX* box, CopyFn real);

} // namespace sh2vr::wirepaint
