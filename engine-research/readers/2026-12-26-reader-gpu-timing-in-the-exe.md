# 2026-12-26, reader: can the game's own program file give the graphics card's time per drawing step?

From: the /lm session's one background reader (job SH2-163). Desk work on `SHProto-Win64-Shipping.exe` on disk
(142,126,592 bytes, image base 0x140000000). Nothing run, no connector, nothing else written.
Tools: `dev-archive/recon/2026-12-26b-glass-and-light-no-game/strxref.py`, the toolkit's `static-disasm.py`, and two
throw-away scanners of my own (every rip-relative reference to an address; every function that is only "read one
number and return"). Addresses are `exe + 0x...` (add the image base).

**Short answer: no. The engine's per-step card timers are compiled out of this shipping build. What is left is ONE
number for the whole frame, in a global that can be read. Per-step times need our own timestamp queries.**

## 1. Which names exist, and whether code uses them

| Name | In the file | Used by code | What that means |
| --- | --- | --- | --- |
| `r.GPUStatsEnabled` | **no** | - | the engine's live per-step card timer ("stat gpu") is not in this build `[inferred-static]` |
| `r.GPUStatsMaxQueriesPerFrame` | yes, +0x68E77B8 | one place, +0x32A1C46 (D3D12 code): a look-up BY NAME, result kept at +0x818ECD8; null is handled (+0x32A1B9E `test rdi,rdi / je`) | nobody registers it; D3D12 only tries to set it if it exists `[inferred-static]` |
| `r.GPUCsvStats*`, `r.GPUTracing*`, "stat gpu", `STAT_GPU`, `STATGROUP_GPU`, "GPUProfiler", "Total GPU", "Perf marker", "Profiling the next" | **no** | - | no stat group, no log text of the one-frame profile `[inferred-static]` |
| `r.ProfileGPU.Pattern`, `.Root`, `.ThresholdPercent`, `.ShowEventHistogram`, `.ShowLeafEvents`, `.PrintAssetSummary`, `.AssetSummaryCallOuts`, `.Sort`, `.Screenshot`, `.ShowUI`, `.ShowTransitions` | yes (+0x6AEC5D8 ... +0x6AEDAF0, +0x690C7B8) | registered (for example `.Root` at +0xAADEA1, `.ShowUI` at +0xAAE8AB, `.Screenshot` at +0xAAE79B); `.Root` is also looked up by name at +0x3FA59B2 | the settings exist; a piece of the tree-printing routine that reads `.Root` is still there `[inferred-static]` |
| "ProfileGPU" (the command word) | yes, +0x6833CF0 | one place, +0x2BB7DB1: it only BUILDS that text and hands it on | no handler found: no "PROFILEGPU" text in either encoding, no second user `[inferred-static]`. That the command does nothing is `[hypothesis]` (not run) |
| `r.ProfileGPU.PrintAssetSummary 1`, `r.ShowMaterialDrawEvents 1` (texts with the value in them) | yes, +0x6833B90, +0x6833BD8 | +0x2B9C255, +0x2B9C28D | command texts built in code, not handlers |
| `r.EmitMeshDrawEvents`, `r.ShowMaterialDrawEvents`, `r.Nanite.ShowMeshDrawEvents` | yes | registered (+0xA2F572 for the first) | names of drawing steps can be switched on as "events"; see section 4 |
| `r.RDG.Events`, `r.RDG.Debug*`, `r.RDG.DumpGraph` | **no** | - | the render graph's own event and debug switches are compiled out `[inferred-static]` |
| `r.GPUCrashDebugging` (+ `.Aftermath.*`) | yes, +0x6907890 | five places (+0xAAA94B, +0x323B042, +0x326F62D, +0x3F2154E, +0x3FB3F3E) | alive; "Breadcrumbs '%s'" (+0x6AF25B0) and `RHI.Breadcrumbs` (+0x690B980) are there too: a crash aid, it keeps names, not times |
| `r.DynamicRes.FrameTimeBudget` | yes, +0x702BD60 | registered at +0xB0AA9E; its value is read at +0x4AA8EAB | alive |
| `r.DynamicRes.GPUTimingMeasureMethod` | yes, +0x702C500 | registered at +0xB0B0FB (value pointer kept at +0x82A62A8); read at +0x4AA21F1 | alive: 0 = the whole-frame number of section 3, 1 = timestamp queries |
| `r.DynamicRes.OperationMode`, `.MinScreenPercentage`, `.MaxScreenPercentage`, `.HistorySize`, `.MaxConsecutiveOverbudgetGPUFrameCount` and the rest | yes | registered (+0xB44C4B, +0xB0AEDB ...) | the whole dynamic-resolution heuristic is in the build |
| "Timestamp Query Heap", "... Result Buffer", "... (Copy)" | yes, +0x690EBE8, +0x690EC20, +0x690EC68 | +0x3277726, +0x327772D (the routine that makes D3D12 query heaps, picking a name by heap type) | D3D12 timestamp queries are compiled in and can be made `[inferred-static]` |
| `GetTimestampFrequency`, `GetClockCalibration` (assert texts), "GpuTimestampFrequency" | yes, +0x690E5D0, +0x690E620, +0x6907B88 | not followed | the card's clock is read and matched to the processor's |
| `r.NVIDIATimestampWorkaround` | yes, +0x6901DC8 | registered at +0x9D88AB | alive |
| `r.GPUBusyWait`, "GPUFrameTime", "RHIGetGPUFrameCycles", "FD3D12BufferedGPUTiming", `r.RHI.*FrameTime`, PIX event names ("PIXBeginEvent", "WinPixEventRuntime") | **no** | - | shipping builds keep no such names; PIX markers are not compiled in |
| `r.D3D12.GPUTimeout` | yes | not followed | not a timer for us |

## 2. `r.GPUStatsEnabled` and ProfileGPU: is the code behind them still there?

- **`r.GPUStatsEnabled`: neither the name nor a registration.** The live per-step timer cannot be switched on by a
  console variable. `[inferred-static]`
- **ProfileGPU: half there, and useless as it stands.** The eleven `r.ProfileGPU.*` settings are registered and one
  routine still reads `.Root` (+0x3FA59B2, by name, kept at +0x825F0F8), so some of the tree code survived. But no
  command handler was found, and none of the report's texts are in the file, so even if the tree were gathered it
  would be printed nowhere. `[inferred-static]` for what is missing; "cannot be made to work" is `[hypothesis]`.

## 3. The global with the whole frame's card time

**`exe + 0x82D09C0`, a 32-bit unsigned number, in processor-clock ticks.** Milliseconds = that number x the 64-bit
float at `exe + 0x8065310` (seconds per tick) x 1000.

How it was found `[inferred-static]`:

- The dynamic-resolution routine (around +0x4AA21B2) reads the render thread's time at +0x827068C, then tests the
  byte at +0x825E24D and the measure method (`[+0x82A62A8] + 4 == 1`). Otherwise (+0x4AA2575) it calls function
  number 0x3A8 / 8 = 117 of the graphics layer object (pointer at +0x825E3E0) and turns the result into milliseconds
  with the same two constants.
- In the D3D12 code two functions are nothing but "return the number at +0x82D09C0": +0x3244FE4 and +0x3268B30. The
  frame-time display code reads the same address at +0x4916174, right beside the render thread's and RHI thread's
  times.
- It is written at +0x3236BC7 (D3D12, end of frame): a timing divided by the card clock's frequency (+0x825A160) and
  by seconds per tick (+0x8065310). **That write happens only when the byte at +0x825E349 is non-zero and the number
  at +0x7E27E10 is 1; otherwise 0 is written.** Other writers: +0x32A6E88 (D3D12), +0x3F1AC6A (or 0 at +0x3F1AC75),
  +0x3F6A92F, +0x492992D. Which of them runs in this game was not worked out.

How sure: the address and its meaning, fairly sure (three independent readers agree). **That it holds a non-zero,
sensible number in the running game under the injector: `[hypothesis]`**, one read of four bytes settles it.

What it is NOT: it is one number for the whole frame, both eyes together, from the frame's first to its last command
on the card's own clock (so it includes time the card waited). It cannot split the "left with everything off" lump.
Its use: an honest card-side frame time when the headset's 13.9 ms cap hides a saving. Neighbours worth reading with
it: render thread time +0x827068C, RHI thread time +0x8270690 (same units).

## 4. The mod's own source: does anything time the card per step?

- `rdglist.cpp`: lists every picture of a frame (made, kept, handed in). No times.
- `cmdcount.cpp`: counts submits, lists, draws, compute jobs, barriers, pipeline changes a frame, split by stage. Counts
  only, no times. It already stands in the command list's function table (places 9 to 59) on every list.
- `gpustate.cpp`: remembers what a list has bound (pipeline, heaps, compute arguments) to put it back after our own
  passes. Marked "compile-verified, NOT run". No times.
- `selfprof.cpp`: the processor time of our own plugin's parts (QueryPerformanceCounter). Not the card.
- `hitchlog.cpp`: counts and processor-times the making of pictures, buffers and programs in long frames. Not the card.

None of them measures the card. `[inferred-static, the source read]`

## 5. The best route to per-step card times

1. **Our own timestamp queries.** `[hypothesis: design, nothing built]` The build can make D3D12 timestamp heaps
   (section 1), and `cmdcount.cpp` already sees every draw with its stage (targets, size, which eye). Add: one
   timestamp heap of ours, an `EndQuery(TIMESTAMP)` each time the stage changes on a list, `ResolveQueryData` at the
   list's close, read back a few frames later, converted with the queue's `GetTimestampFrequency`. Result: card
   milliseconds per stage (depth pass, main pass, the two decal passes, each shadow picture, each compute block),
   per eye.
   Limits: compute jobs have no target to tell stages apart (Lumen, the fog, DLSS are compute), so they need a
   second key: the pipeline in use (`gpustate.cpp` tracks it) or the picture written. Timestamps on different lists
   only add up cleanly while lists run one after another on the card, which is the game's own way (the worker way
   stays off).
2. **Names for the steps** `[hypothesis]`: `r.EmitMeshDrawEvents 1` and `r.ShowMaterialDrawEvents 1` exist, but with
   PIX markers compiled out the names probably never reach the command list; they would have to be caught at the
   engine's own "push event" call. Not looked for. Without names, stages are told apart as `cmdcount.cpp` does it.
3. **Cheap first step, no build:** read `exe + 0x82D09C0` once in play. If it is alive it gives the card-side frame
   time for every on/off test at capped places.

## Not established

- Anything live: whether +0x82D09C0 is non-zero in this game, and whether the two conditions at +0x3236B49 hold.
- What the code at +0x2BB7DB1 does with the "ProfileGPU" text, and where the one-frame profile's trigger flag is.
- Whether the engine's event names reach D3D12 in this build (the "push event" routine was not located).
- Which entry of the graphics layer's function table is which, beyond number 117 as read above.
