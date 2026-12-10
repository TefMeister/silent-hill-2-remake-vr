# Reader, 2026-12-10: the nine other callers of QueueAsyncCommandListSubmit (0x3fbc550)

From: the background reader of the live session. Static reading only (capstone + pefile through `xs.py`, no game,
no ghidrust). All addresses are RVAs in `SHProto-Win64-Shipping.exe`. Nothing here was measured live; every line is
either read from the exe (`[inferred-static]`), from memory of UE 5.1 source (`[reported]`), or a guess
(`[hypothesis]`). The two Dispatch sites (0x3835769, 0x3835850) were not redone.

## 1. Answer to the main question

**The render graph's submit of its parallel-execute pass sets is the call at 0x3fea043, inside FRDGBuilder::Execute
(function start 0x3fe9890). It passes translate priority 0 (Disabled) and min-draws 0. Your belief is confirmed.**
`[inferred-static]`

- Why this is FRDGBuilder::Execute: the same function references the strings "Graph Epilogue",
  "FRDGBuilder::Compile", "FRDGBuilder::CompilePassBarriers", "FRDGBuilder::SetupParallelExecute",
  "FRDGBuilder::SubmitBufferUploads" and "DispatchParallelExecute", and it is called from 30 places (every
  `GraphBuilder.Execute()`). `[inferred-static]`
- What the code around it does, per pass in the execute loop (pass array at builder+0x78): pass flag byte at
  pass+0x30, builder byte +0x781 (parallel execute enabled for this graph), then
  `set = ParallelPassSets[pass+0x184]` (array at builder+0x390, 0x38 bytes each), a spin (`lock cmpxchg` on set+0x30)
  until the set's recording task has finished, then `QueueAsyncCommandListSubmit(ArrayView{set, 1}, 0, 0)` on the
  immediate list at builder+0x50. So the set itself starts with an `FQueuedCommandList` (list pointer at +0, the
  optional draw count at +8/+0xC), one set per call, never several lists merged. After the call: a loop over
  set+0x28's pass (scope/breadcrumb bookkeeping on the immediate list +0x210), then if byte set+0x31 is set
  (bDispatchAfterExecute) it calls 0x3fa9a20 and 0x3fb2860 on the immediate list (the dispatch flush).
  `[inferred-static]` (field names are `[reported]`)
- The instruction that sets r8d, and r9d:

  | address | bytes | instruction |
  | --- | --- | --- |
  | 0x3fea025 | `b8 01 00 00 00` | mov eax, 1 (the view's count; still 1 at the call) |
  | 0x3fea031 | `45 33 c9` | xor r9d, r9d (min draws = 0) |
  | **0x3fea038** | **`45 33 c0`** | **xor r8d, r8d (priority = Disabled)** |
  | 0x3fea043 | `e8 08 25 fd ff` | call 0x3fbc550 |

- So every RDG pass that RDG records on a task thread (r.RDG.ParallelExecute) is replayed INLINE on the RHI thread
  by the lambda 0x3f9e0c0, never translated in parallel. With r.RDG.ParallelExecute 0 the passes go straight into
  the immediate list, which is also translated on the RHI thread: either way the decal passes are translated on the
  RHI thread. This fits your measurement that r.RDG.ParallelExecute 0 only cost +0.25 ms. `[inferred-static]` for
  the exe; `[hypothesis]` that the decal passes are actually in parallel sets in this build (not checked: it depends
  on their pass flags and r.RDG.ParallelExecutePassMin/Max, `[reported]`).

## 2. All nine sites

| call | r8d (priority) | r9d (min draws) | what it most likely is | carries |
| --- | --- | --- | --- | --- |
| 0x33c8bcb | 0, `xor r8d,r8d` at 0x33c8b9d | 0, at 0x33c8b95 | RDG `AddCommandListSetupTask`, inlined into GPUScene upload (function 0x33c85c0, called from the function using "GPUScene.UploadDynamicPrimitiveShaderDataForView"): `FGPUScene::UploadGeneral` for dynamic primitives | buffer uploads (no draws) |
| 0x33c93a5 | 0, at 0x33c936e | 0, at 0x33c9363 | the same, second template copy (0x33c8e00, called from "GPUScene.Update") | buffer uploads |
| 0x375d8c3 | **1 (Normal)**, `lea r8d,[rsi+1]` at 0x375d8a1, esi = 0 | 0, at 0x375d8b0 | ray-tracing dynamic geometry update, most likely `FRayTracingDynamicGeometryCollection::DispatchUpdates` (0x375ce40), called from an RDG pass lambda (0x33468f0, pass vtable 0x692e9a0 installed in the function with "RayTracingUpdate" / "RayTracingEndUpdate" / "DynamicGeometry.BLASSharedScratchBuffer"); the scene's virtual +0x3b0 gives the collection | an array of lists (inline TArray at frame+0x1410, count +0x1428); compute, only with ray tracing on |
| 0x3fdc159 | 0, at 0x3fdc12c | 0, at 0x3fdc129 | RDG: a lambda (0x3fdc050) that waits for the builder's setup tasks (array builder+0x3b0, the one AddCommandListSetupTask appends to) and two task events, then submits the list at builder+0x460 and clears it: the buffer-upload list of `FRDGBuilder::SubmitBufferUploads` | buffer uploads |
| **0x3fea043** | **0, at 0x3fea038** | 0, at 0x3fea031 | **`FRDGBuilder::Execute`: each parallel pass set** (section 1) | **the RDG passes: draws** |
| 0x40b5b7f | 0, at 0x40b5b69 | 0, at 0x40b5b54 | the render-command fallback of the helper below: a render-thread task (vtable 0x6b30600, slot 1 = 0x40b5b30, the vtable is installed at 0x4e62c1b by 0x4e62a80 which 0x4e573c0 calls); gets the immediate list (0x40399a0), submits the captured list at task+0x50 | whatever that helper recorded |
| 0x4cc73c4 | 0, at 0x4cc73ae | 0, at 0x4cc73ab | material uniform-expression cache update: 0x4cc7240, called only from 0x4cc7440 which uses "FMaterialRenderProxy deleted and GC mark was: %i" = `FMaterialRenderProxy::UpdateDeferredCachedUniformExpressions` (its async updater) | uniform-buffer updates |
| 0x4e57441 | 0, at 0x4e5742b | 0, at 0x4e57428 | 0x4e573c0: an Engine helper that, at its end, wraps what it recorded into a new FRHICommandList (0x260 bytes, ctor 0x3f98830) and submits it: directly if on the rendering thread (this site), | skinning / morph buffer updates ("MorphData" caller 0x4e9be40, 9 callers in all) |
| 0x4e574a4 | 0, at 0x4e5748e | 0, at 0x4e5748b | ... the same helper's second branch (byte 0x82706a0 clear and 0x2c2e480 true), else it enqueues the render command whose body is 0x40b5b7f | same |

Tags: the r8d/r9d values and the call structure are `[inferred-static]`; every engine function name above is
`[hypothesis]` resting on the strings and call shapes listed, with the 5.1 names `[reported]`. Only 0x3fea043 is
also backed by a cluster of exact RDG strings in its own function.

So the one site that hands parallel translation real draws is 0x3fea043. Apart from Dispatch, the only caller
that already asks for parallel translate is 0x375d8c3, and that is ray tracing, which is off in this mod
(`[hypothesis]` that it never runs; not checked live).

## 3. Patching 0x3fea038 from 0 to 1: what can be seen

- The callee reads the FULL 32-bit r8d (`mov r12d, r8d` at 0x3fbc57e, stored as a dword at rsp+0x74,
  `test r12d, r12d` at 0x3fbc627). So `mov r8b, 1` (`41 b0 01`) is NOT safe: it leaves the upper bytes of r8 as
  they were. `[inferred-static]`
- A same-length patch that is exact: **0x3fea038 `45 33 c0` -> `44 8b c0` (mov r8d, eax)**. eax is 1 there
  (set at 0x3fea025, only stored to [rbp+0x28] in between). `[inferred-static]`; capstone decodes `44 8b c0` at
  0x3fea038 as `mov r8d, eax`.
- Things that make it safe-looking: the view holds ONE list (the set), never several merged, so the batching loop
  (0x3fbc720: lists with the draw count set are merged until the sum reaches min draws; a value at
  [[0x825DAB8]+4], probably a cvar, gates the merge) has nothing to merge; with min draws 0 each set is its own translate job. The
  set's recording is finished before the call (the spin on set+0x30). `[inferred-static]`
- Things to watch, none proven unsafe:
  1. Every parallel-translate call first calls 0x3fa9a20 on the immediate list (0x3fbc64d), the same call RDG uses
     for "dispatch after execute". With one call per pass set that is one extra dispatch per set per graph, and
     every set becomes its own D3D12 command list (more Close/ExecuteCommandLists, which already cost 1.8 ms).
     `[inferred-static]` for the call, the cost `[hypothesis]`.
  2. Translating on a worker gives the commands a fresh, non-immediate D3D12 context. Anything in an RDG pass
     that silently needs the immediate context (occlusion/timestamp queries, GPU profiler scopes, the breadcrumb
     bookkeeping that runs right after the call at 0x3fea063 on immediate+0x210) could misbehave or crash.
     Dispatch's lists already go this way in this build, which is some comfort for draw work. `[hypothesis]`
  3. The patch also affects every other graph (every one of the 30 Execute callers), not only the main scene.
     `[inferred-static]`
  4. The patch does nothing with r.RDG.ParallelExecute 0, and nothing unless the D3D12 flag (0x825E372) and the
     separate-RHI-thread flag (0x825E1F1) are both set, as you found. `[inferred-static]`
- Not found: no per-list flag is checked at this site before the call (the only flags read are the pass flag byte,
  the builder's parallel-enabled byte and set+0x30 / set+0x31). `[inferred-static]`

## 4. Not done

- Not checked live which passes end up in parallel sets (the decals or not); a breakpoint or a counter on
  0x3fea043 per frame would tell how many sets a frame has and so how many translate jobs the patch makes.
- The ray-tracing site's function name rests on strings in its caller, not in itself.
