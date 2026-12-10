// cmdcount.h -- HOW MANY GRAPHICS COMMANDS A FRAME (2026-12-10, b081, row SH2-049). A measuring tool, off by default.
// The RHI thread is the limit at the armory, and stack samples say its Direct3D time goes into opening, closing and
// submitting command lists and into state changes ("barriers"), not into draws (dev-archive/recon/
// 2026-12-10f-rhi-thread-profile). This counts them: with sh2vr_cmdcount.txt in the profile (looked for every 2 s),
// the queue's ExecuteCommandLists and the lists' Close / Reset / draws / Dispatch / ResourceBarrier / ExecuteIndirect /
// SetPipelineState are counted and one log line a second gives the numbers per frame, for all threads and for the
// presenting (RHI) thread alone. No file: nothing is touched. Once on, the counting stays until the game closes.
#pragma once

namespace sh2vr::cmdcount {

void on_present();   // the presenting thread

} // namespace sh2vr::cmdcount
