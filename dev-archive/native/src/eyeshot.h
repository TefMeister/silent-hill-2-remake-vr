// eyeshot.h -- A TOOL, not a feature (2026-12-18, the double picture, [ID SH2-045]): A PICTURE OF WHAT BOTH EYES WERE
// DRAWN, SAVED TO A FILE ON ASK, so a session can see a fault on the real headset with nobody wearing it. The flat
// window shows nothing useful in VR and the connector's screenshot only reads that window.
//
// How: it rides in the stand-in dlssprobe.cpp keeps in the game's DLSS call. The picture handed to DLSS is the game's
// own drawn picture, both eyes side by side at the inner size, before the upscale: the reflections are in it. One
// small compute step writes it at half size into a picture of ours (tone-mapped to 8 bits), that is copied to a read-back
// buffer, and six calls later written out as a BMP. It runs just before DLSS's own work, on the same command list, and may
// touch ONLY what DLSS changes too (heaps, compute root signature, program): that much the game puts back, no more. Up to
// b211 it was a drawing, and every snapshot blacked out the right eye for a frame (F-762, 2026-12-29).
//
// ASK: save `sh2vr_eyeshot.txt` in the profile (a new modification time = one picture). Its first number is the
// brightness multiplier (default 1.0). A second word "out" (as in "1.0 out", SH2-170) asks for the FINISHED picture
// instead: what DLSS hands back, both eyes, full size (what the headset gets, before the tone curve). The answer: `sh2vr_eyeshot.bmp` beside it and one log line. No file: nothing.
#pragma once

struct ID3D12GraphicsCommandList;
struct ID3D12Resource;

namespace sh2vr::eyeshot {

bool tick(float delta);   // the game thread: was a picture asked for; true while the ask file exists (dlssprobe installs its stand-in then)
// b106: the game calls DLSS once per eye, each call with its OWN double-wide picture of which only that eye's half
// is drawn (the other half is whatever was there). So each call's own part (its base and size) is taken, the two
// parts side by side make the saved picture.
void on_evaluate(ID3D12GraphicsCommandList* list, ID3D12Resource* color, unsigned base_x, unsigned base_y, unsigned part_w, unsigned part_h, ID3D12Resource* output = nullptr);   // the render thread, from the DLSS stand-in, before the call is passed on

} // namespace sh2vr::eyeshot
