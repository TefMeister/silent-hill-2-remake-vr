# 2026-12-10h: the cores test: the switch is already on; it is the render graph that asks for the slow way (b085, no new build)

/lm, Fable, prompt C (row SH2-049), Tefa away. Static first (no game running, no ghidrust: a small script over the
program file, `dev-archive/recon/2026-12-10h-cores-test/xs.py`), then ONE start on the pretend headset from
`prison-armory-all-weapons`, read only. Closed by the window's own close; saves put back, 14 files the same by hash;
`sh2vr_cmdcount.txt` removed. The background reader (Opus, static, no ghidrust) classified the callers:
`engine-research/readers/2026-12-10-reader-queue-submit-callers.md`.

**In one line:** Unreal's "hand the drawing commands to worker threads" switch is ON in this game. The busy thread
still replays more than half of its work alone because the render graph (the part of the engine that draws nearly
everything, the decals too) asks for the one-thread way every time, by a constant in its code. The lever is three
bytes at that one call. Nothing was changed: prompt C said to stop here when the switch reads true.

## 1. What was found in the program file (all RVAs, SHProto-Win64-Shipping.exe)

| RVA | what | how sure |
| --- | --- | --- |
| 0x825E372 | `GRHISupportsParallelRHIExecute` (byte) | `[inferred-static]` written 1 by the D3D12 start-up (0x32a1b1c, 0x32a1b63); set as "setting > 1" at 0x3f363bc beside 0x825E370 = "setting != 0" (the Vulkan RHI's two lines, `[reported]`); read at 0x3fbc630 in the queuing function exactly where 5.1's source reads it |
| 0x825E370 | `GRHISupportsRHIThread` | same place, `[inferred-static + reported]` |
| 0x825E1F1 | "the RHI runs in its own thread" (byte, 232 readers) | `[inferred-static]` |
| 0x3fbc550 | `FRHICommandListImmediate::QueueAsyncCommandListSubmit(this, lists, priority r8d, min draws r9d)` | `[inferred-static]` the test at 0x3fbc627: priority != 0 AND 0x825E372 AND 0x825E1F1, else the inline way |
| 0x3f9e0c0 (body 0x3f9e0db) | the INLINE way: a queued command that runs each sub-list's Execute on the RHI thread with the immediate list's contexts, then deletes it (0x260 bytes) | `[inferred-static]`; this is the 53 to 55 % of the RHI thread |
| 0x3f9e1e0 (through 0x3fa13f0) | the WORKER way's task body: fresh empty contexts, Execute each list of the batch, then the RHI's finalize (vtable +0x4a8) for each context the list opened, the result kept for an ordered submit | `[inferred-static]`; matches 5.1's source `[reported]` |
| 0x3835690 | `FParallelCommandListSet::Dispatch` (the mesh passes): asks for the worker way (priority = high flag + 1, min draws x 4/3) when the switch is on, the list count >= `r.RHICmdMinCmdlistForParallelSubmit` and the draws reach the minimum; else priority 0 | `[inferred-static]` |
| **0x3fea043** | **the render graph's call (inside `FRDGBuilder::Execute`, 0x3fe9890; strings "DispatchParallelExecute", "SetupParallelExecute" in it): one list per call, `xor r9d,r9d` at 0x3fea031, `xor r8d,r8d` at 0x3fea038 (`45 33 c0`) = priority Disabled, always** | `[inferred-static]`, the reader's find, read again by me in the file and in the live game's memory (the same ten bytes) |
| the other callers | GPU-scene uploads, RDG buffer uploads, material uniform updates, skinning: all priority 0; the ray-tracing geometry update asks for 1 (ray tracing is off here) | the reader's table, `[inferred-static]`, engine names `[hypothesis]` |

## 2. Live, read only `[verified-live 2026-12-10, n=1 start, pretend headset, armory, b085]`

- `GRHISupportsParallelRHIExecute` = **1**, `GRHISupportsRHIThread` = 1, own RHI thread = 1.
- `r.RHICmdMinCmdlistForParallelSubmit` = 1, `r.RHICmdMinDrawsPerParallelCmdList` = 64.
- The RHI thread, 7,351 samples in 20 s: **53.4 % in the inline replay (0x3f9e0db)**, 17.6 % handing the picture
  over, 11.2 % finalize and submit: the same shape as 2026-12-10f `[measured]`.
- Base frame time this hour: **12.65 to 16.55 ms on five readings of the same thing** (the reader was reading the
  program file beside it; other load not looked for). Tonight's times are no base for anything `[measured]`.

So prompt C's question is answered: of the two conditions, **the switch is on; the caller's priority is what is off**,
and the caller that matters is the render graph. That also explains every earlier reading: `r.RDG.ParallelExecute` 0
changes nothing (recorded on a task thread or not, the replay is inline on the RHI thread either way), and the
min-draws settings change nothing (they only steer the mesh passes, which already go the worker way when big enough).

## 3. The lever, NOT pulled

Three bytes in memory at 0x3fea038: `45 33 c0` (priority 0) -> `44 8b c0` (`mov r8d, eax`; eax is 1 there, set at
0x3fea025) = priority Normal for every render-graph pass list. Each list would then be replayed by a worker task
with its own D3D12 context and command list, and only submitted in order by the RHI thread.

What is NOT known, and why it is a test and not a setting:
- **Epic left it off in 5.1** and switched render-graph parallel translate on only in later engine versions
  `[reported, from memory]`. Something in 5.1 may not survive it: queries opened in one list and closed in another,
  profiler scopes, a pass that leans on state the immediate context still holds. `[hypothesis]`
- The inline lists run with the immediate list's contexts; the worker lists start with none and open their own. A
  list that draws without first opening a pipeline would crash at once (that would at least show quickly).
- It touches every render graph of the frame (about 30 callers build one), not only the main scene.
- One more command list per pass list: the 73 lists a frame could become many more, and closing and submitting them
  is already 1.8 ms. The win could be eaten or turn into a loss. `[hypothesis]`
- Whether the decal passes really sit in the render graph's parallel sets was not checked (they are plain passes, so
  they should) `[hypothesis]`.

**The step that runs last:** the bytes are read each time the render thread ends a graph, so a change while running
takes hold on the next frame; nothing of ours runs after it. Tools made for the test, unused so far:
`mem.py` (read / poke by RVA, no debugger) and `abpoke.py` (the bytes in, a reading, the bytes back, also when the
reading fails; `--hold` for a thread sample or pictures).

## 4. Left, in order

1. THE TEST (pretend headset only, the named armory save): `abpoke.py 3fea038=448bc0`, first with `--hold` for 30 s
   (does it crash, does the picture stay), then `rhiprof.py sample` (has 0x3f9e0db's share moved to worker
   threads?), `count.py` (command lists and submits per frame), A/B/A three rounds on a QUIET PC, pictures on and off
   pixel by pixel (stencilpics.py's way), both eyes. A crash is a finding: where.
2. If it crashes or loses: the same for priority only on big lists (a small code cave that asks for the worker way
   when the list's draw count is over a threshold), or only for the two decal passes.
3. If it pays and holds 10 minutes of the armory and a walk outside: a plugin switch, off by default, then Tefa's eyes.
4. Find what loads the PC in the evening before any timing (12.65 to 16.55 ms on one build).
