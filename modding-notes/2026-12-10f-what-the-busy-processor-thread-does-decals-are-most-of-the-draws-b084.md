# 2026-12-10f: what the busy processor thread really does: decals are most of the draws (b081 to b084)

/lm, Fable, the pretend headset, the prison armory (`prison-armory-all-weapons`), Tefa away. Tefa, the same evening,
on the nearest-lamp shadow ideas: "can it mean that i see shadow appear when i get closer to something? if that is the
case, can't use it, will break immersion" (both dropped), and: "can you please keep grinding the cause for processor
98% busy, there must be a way to make it better". Five starts, all closed by the window's own close; saves put back,
14 files the same by hash.

**The method changed: no more switches flipped blind.** Three new tools say what the RHI thread does, then what each
part of the picture costs in exact counts, with no timing noise.

## 1. The tools (all in `dev-archive/recon/2026-12-10f-rhi-thread-profile/` unless said)

- `rhiprof.py sample / report / diff`, `tree.py`: thousands of stack samples of one thread (waitstacks.py's walker, no
  debugger), kept raw; the game's functions are told apart by the program file's own function table (.pdata), so no
  symbols are needed. `tree.py` prints the call tree from the thread's root.
- `getpdb.py` + `d3dcalls.py`: Microsoft's PUBLIC symbol files for D3D12Core, dxgi, win32u and ntdll (fetched by the
  id inside each dll; nothing about this PC is sent) name the Direct3D calls the samples sit in.
- **`cmdcount.cpp` (b081 to b083), switch file `sh2vr_cmdcount.txt` in the profile, off by default:** the plugin
  counts, per frame, the queue's submits and the lists' Close / Reset / draws / Dispatch / ResourceBarrier /
  ExecuteIndirect / SetPipelineState, and splits the draws by STAGE (viewport size, left edge = which eye, colour
  targets, depth). Two log lines a second. `count.py` and `stages.py` flip console settings and print the change in
  counts: exact, repeatable, a 7 s test each.
- `cvnames.py <prefix>`: the console setting names that exist in the program file (UTF-16 search).

## 2. What the RHI thread's 12.4 ms is `[measured 2026-12-10, simulator, armory, b080, 7554 samples in 20 s]`

| share | ms | what |
| --- | --- | --- |
| 55 % | 6.9 | replaying the frame's drawing commands (nested command lists), spread thin over hundreds of functions |
| 17 % | 2.1 | handing the picture over (Present): Streamline -> the injector -> the OpenXR layers -> the pretend headset. 1.0 ms of it is the pretend headset and its preview window (a real headset does not have that), **0.32 ms is Discord's overlay hook**, about 0.5 ms the injector's own copies |
| 14 % | 1.8 | closing and submitting command lists |
| by module at the leaf | | the game's own code 36 % (4.5 ms: Unreal's per-draw state work), the NVIDIA driver 34 % (4.2 ms), kernel doorways 11 % (1.4), D3D12Core 6 % |

Inside Direct3D (40 % = 5.0 ms): ExecuteCommandLists 0.93 ms, ResourceBarrier 0.88, command list Reset 0.58, Close
0.32, DrawIndexedInstanced 0.32, Dispatch 0.21, Signal 0.21, CopyDescriptors 0.15, DRED's auto-breadcrumbs 0.13
(something has DRED on, though `r.D3D12.DRED` reads 0).

The threading settings are as they should be and change nothing: `r.RDG.ParallelExecute` 0 (+0.25 ms), `r.RHICmdWidth`
2 (+0.10), `r.RHICmdMinDrawsPerParallelCmdList` 1024 (-0.30), `r.RHICmdBypass` 1 (-0.07) `[measured n=1 each]`.

## 3. The counts per frame `[measured, exact, b081/b083, the same spot]`

**4,300 draws + 500 indirect draws, 2,600 pipeline changes, 2,400 barriers in 750 calls, 344 compute jobs, 73
command lists in 32 submits.** By stage, both eyes together (each eye 743 x 812 on the pretend headset at size 58):

| stage (colour targets + depth) | draws | what it is (how it was told) |
| --- | --- | --- |
| 1 + depth | 1,372 | **decals**, a second pass (falls by 1,006 with the decals faded out) |
| 3 + depth | 1,166 | **decals**, the DBuffer pass (falls to 0 with the decals faded out) |
| depth only | 1,131 (+101 indirect) | the depth pre-pass; 115 of it is the custom-depth pass; occlusion queries are in here too |
| 6 + depth | 319 (+166 indirect) | **the main scene pass: only 319 draws** |
| everything else | about 150 | shadows are only about 240 draws in all; lamps (distance scale 3 -> 1) 320 |

- **Decals are 2,500 of the 4,400 draws: about 580 decals per eye, each drawn in two passes.** Unreal does not
  hide-test decals: every decal in the view's direction is drawn, walls or not.
- With nearly all decals faded out (`r.Decal.FadeScreenSizeMult` 0.01: -2,170 draws) **the armory picture hardly
  changes** (`armory-decals-1.png` against `-0.1.png` and `-0.01.png`): most of those decals are behind walls or too
  small to see from here. Time: -1.47 ms; at 0.1: -0.67 ms `[measured n=1, the PC under other load]`.
  FadeScreenSizeMult itself is NOT the fix: decals would fade in as James walks up (what Tefa refused for shadows).
- Occlusion culling works hard here: `r.AllowOcclusionQueries` 0 adds 2,220 draws to the main pass alone.
- Not Nanite-bound: `r.Nanite` 0 changes the draws by +15.
- 30 other settings (view distance, LOD, fog, bounce light, reflections, translucency, hair, instancing ...) move the
  draw count by under 30: lists in `count.py`'s runs of this evening (the log of the session).

## 4. b084: the decal mask step off, a free one `[measured 2026-12-10, simulator, armory]`

- The engine draws every decal that is large on screen TWICE: a stencil mask, then the decal, to save the card some
  shading (`r.Decal.StencilSizeThreshold` 0.1). At -1: **756 fewer draws (4,360 -> 3,605) and 1,420 fewer pipeline
  changes (2,614 -> 1,194) a frame.**
- Time: **-0.67 and -0.87 ms** (A/B/A twice; base 17.2 ms that hour, see section 5) `[measured n=2]`.
- Picture: two pictures each way compared pixel by pixel; the room is the same; the only differences are James's
  moving arm and dust motes, as between two pictures of the same setting (`armory-stencil-diff-x8.png`, top = on
  against off, bottom = noise) `[measured n=2 pairs]`.
- In the build: `tuning.cpp` DRAW_ROWS level 1 (`sh2vr_lessdraw.txt` 0 gives the game's 0.1 back). Proven on b084
  after a fresh start: draws 3,665, pipeline changes 1,199, the log's "5 value(s) put".
- **Not known yet:** the card shades a little more without the mask; on the real headset's bigger picture that could
  cost card time. One worn check (the frame time with the file at 0 and at 2).

## 5. ⚠️ The base frame time moved during the session: 12.4 ms, then 16.5 to 17.5 ms

From about 19:50 every reading sat near 17 ms (58 a second) with the RHI thread still 95 % busy (16.3 ms of
processor time for the same commands). The same build read 12.4 ms at 19:27. What ran beside the game from then: the
background reader's `ghidrust` at one full core (decompiling the program file), OBS (the automatic working video),
Spotify, Discord; the processor 45 % busy overall. Cause not proven; the reader's analysis is the suspect
`[hypothesis]`. **Counts are not affected; times of this evening after 19:50 are comparisons (A/B/A), not absolute.**
Rule for next time: no heavy analysis by the reader while a timing runs; check `threads2.ps1`'s frame rate against
the last known base before trusting a number.

## 6. What is left, in order of size

1. **Decals nobody can see (the big one, about 1,700 draws after b084, perhaps 1 ms):** our own hide test. Proposed
   shape: each decal follows the engine's own verdict on the surface it lies on (the wall or floor under it: if the
   engine is not drawing that mesh because it is hidden, the decal is not drawn either), so nothing can appear later
   than its own wall does. Needs: the decal list, each decal's surface (one trace or box test when first seen), the
   surface's "recently rendered" reading, and a hard rule that a decal near James or in doubt is always drawn.
   `[hypothesis; design to settle]`
2. **The second decal pass (1 + depth):** what it is in 5.1 (emissive? ambient occlusion?) and whether the game's
   decal material needs it; if every decal goes through it for nothing, that is another 1,000 draws.
3. **Barriers (2,400 a frame, 0.9 ms) and command lists (73, about 2 ms with submits):** engine structure; the
   reader's function names (inbox, when it reports) say whether 5.1 can translate off the RHI thread.
4. **Present, 2.1 ms on the pretend headset:** on the real headset the layer chain differs; sample it worn.
   **Discord's overlay: 0.3 ms every frame** while Discord runs: switch the overlay off for this game.
5. DRED auto-breadcrumbs 0.13 ms: who switches DRED on (Streamline? the injector?).
