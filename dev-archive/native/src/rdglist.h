// rdglist.h -- A TOOL, not a feature (2026-12-19, b110, row SH2-045): THE LIST OF EVERY PICTURE THE RENDERER MAKES
// IN A FRAME, IN ORDER, WITH ITS NAME AND SIZE, saved to a file on ask. OFF unless asked: with no switch file not
// one byte of the game is touched.
//
// Why: the right eye's mess is a picture read without having been filled; what shows is whatever lay in that memory.
// With each picture in its own memory (r.RDG.TransientAllocator 0) the leftovers are one eye's FINISHED full-size
// picture (3072 x 3264, at the left of a 3568 x 3264 sheet, the DLSS output's shape), read with the right eye's
// small-picture coordinates. So the unfilled picture has that sheet's exact shape, and it is made BEFORE the upscale.
// Two lists, one of a clean frame and one of a frame with the mess, name it.
//
// How: the engine makes every one-frame picture through one function (FRDGBuilder::CreateTexture, exe + 0x1071CA0,
// found from the call that makes "Lumen.ScreenProbeGather.ScreenBentNormal" at exe + 0x35A1940; its picture
// description holds the size at + 0x20). Its first five bytes (four pushes) are replaced by a jump to a stub of
// ours that notes the name and the description, then runs the four pushes and jumps back. The five bytes are written
// with every other thread stopped and none standing inside them. Only when the nine bytes there are the ones this
// was found in.
//
// ASK: save `sh2vr_rdglist.txt` in the profile (a new modification time = one list). Its first number = how many
// pictures to note (default settings::RDGLIST_DEFAULT). The answer: `sh2vr_rdglist.tsv` beside it (order, thread,
// width, height, the description's first 48 bytes, name) and one log line.
#pragma once

namespace sh2vr::rdglist {

void tick(float delta);   // the game thread

} // namespace sh2vr::rdglist
