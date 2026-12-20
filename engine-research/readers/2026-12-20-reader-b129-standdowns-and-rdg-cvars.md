# 2026-12-20 reader: b129 stand-downs prepared (camshake, F2) + the RDG parallel cvars in this exe [SH2-086, SH2-049]

Background reader for the /lm session. Static only: nothing launched, attached, deployed or copied into the game or
the UEVR profile. Follows `readers/2026-12-20-reader-live-section-clashes.md` (sections 1.4 and 1.6).

## 1. b129 candidate (not deployed)

Files (staging repo, uncommitted): `staging/silent-hill-2-remake-vr/b129-candidate/`
- `main.lua` (full candidate, CRLF kept like the original), `main.lua.b129.diff` (unified diff against the repo's
  main.lua at ae404b1), `build.sh.PORTED-change.diff` (one line).
- build.sh: `PORTED=(hands ik fire reload buttons doorpush camshake f2)`. pack.sh reads the same line, so releases follow.
  main.lua is already in PATCHED, so `--deploy` copies the candidate once it replaces the repo copy.

What changed `[read]`:
- **F2** (main.lua ~4037): first line of the key callback `if SH2VR_PORTED ~= nil and SH2VR_PORTED.f2 == true then return end`.
  Same runtime check as doorpush; the key stays bound and does nothing.
- **Praydog's shake hooks** (~4141): the class lookup becomes `(not camshakePorted) and find_required_object(...) or nil`,
  so both `find_function` results are nil, neither hook nor the 0x400 native flag is ever set, and the reset block's two
  unmarks skip through their existing `~= nil` guards (the five weapon resets in that block still run).
- **Why not the doorpush style here:** every existing stand-down is checked inside a callback, at run time. The shake
  block runs at LOAD time, and UEVR loads the scripts folder in file-name order, so main.lua runs before
  `sh2vr_ported.lua` and would see SH2VR_PORTED = nil `[inferred-static; the load order is from UEVR's loader, not
  re-read today]`. So the block first does `if SH2VR_PORTED == nil then pcall(require, "sh2vr_ported") end`
  (`require` finds scripts/*.lua: the bridge already does `pcall(require, "shotgun_pump")`). No flag file = hooks as before.
- **Proof line:** b128's once-only `main.lua sees PORTED...` line now also says `camshake= shakehooks= f2=`;
  `SH2VR_PACK_SHAKE_HOOKED` is set right after the hooks. Want after a b129 deploy: `camshake=true shakehooks=false f2=true`.
  `shakehooks=true` with `camshake=true` = the early require failed.

Checks: `luac -p` (Lua 5.4.6) passes on the candidate and the original `[measured]`. A mock run of the new block in
Lua 5.4 with and without a flag file: flag -> class never looked up, hook target nil; no flag -> looked up, hook target
found `[measured, mock objects only]`.
Side effect to expect: with the pack's hooks gone, shake is only off where camshake.cpp turns it off: headset on and no
`sh2vr_camshake_keep.txt`; flat play gets the game's shake back `[inferred-static from camshake.cpp]`.

## 2. SH2-049: RDG parallel cvars in SHProto-Win64-Shipping.exe (142,126,592 bytes, Oct 23)

UTF-16 name strings found, each with one code reference; defaults read from the registration code (immediate value,
or the initial value in .data of the int the variable points to) `[measured]`. Flags 0x20 = render-thread safe.

| cvar | in exe | default |
| --- | --- | --- |
| r.RDG.ParallelExecute | yes | 1 |
| r.RDG.ParallelExecute.PassMin | yes | 1 |
| r.RDG.ParallelExecute.PassMax | yes | 32 |
| r.RDG.ParallelSetup | yes | 1 |
| r.RDG.ParallelExecuteStress | yes | 0 |
| r.RDG.MergeRenderPasses | yes | 1 |
| r.RHICmdMinDrawsPerParallelCmdList | yes | 64 |
| r.RHICmdMinCmdlistForParallelSubmit | yes | 1 |
| r.RHICmdMergeSmallDeferredContexts | yes | 1 |
| r.RHICmdWidth | yes | 8 |
| r.RHICmdMaxOutstandingMemoryBeforeFlush | yes | 256 (KB) |
| r.ParallelBasePass / r.ParallelPrePass | yes | 1 / 1 |
| r.RDG.ParallelTranslate | **no** (0 hits, UTF-16 or ASCII) | - |
| any `r.RHICmd.*` (dotted) / MaxCommandsPerTranslate / MaxPassesPerTranslate | **no** | - |

`ParallelTranslate` appears only inside `TaskGraph.TaskPriorities.ParallelTranslateCommandList(Prepass)` and a help
text. So in this 5.1 build the knobs for "fewer, bigger lists" are PassMin/PassMax (RDG) and
r.RHICmdMinDrawsPerParallelCmdList / r.RHICmdWidth (draw lists); there is no ParallelTranslate switch `[measured]`.
Nothing in our C++, Lua or the user Engine.ini sets any of them today `[read]`. The /gr suggestion (PassMin 8/16,
PassMax 64/128) is testable live through the connector's set_cvar `[hypothesis: effect unmeasured]`.
