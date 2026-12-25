# 2026-12-25 (c): a newer UEVR brings this game nothing, and what moves the power lines (SH2-061, SH2-098)

/pd, Opus, no game running. Two questions of Tefa's answered at the desk; nothing built into the mod.

## 1. A newer mainline UEVR instead of PureDark's fork (SH2-061): no benefit for this game

The research note `external-research/topics/2026-12-12-what-a-newer-uevr-would-bring.md` found the whole difference: four commits, of which
one names this game (the gamma hook landing on a wrong slot, a silent corruption, seen in the log as a failed search right before
"Hooked FRenderTarget!"). The check it asked for, over our own kept logs:

- 14 logs (2026-12-04 to 12-20) hold the hook. **All 14 find the slot, number 5** ("Found FRenderTarget::GetDisplayGamma vtable index: 5"), the
  number the fix is said to give on this game `[measured, logs, n=14]`. So the fork we use never had that fault here, and it is not behind the
  start crash at exe+0x2ae8984 (that crash has its own guard since b196).
- The other three commits: a build date, a copy barrier, the library update that carries the same search `[reported 2026-12-12]`.
- Going over would lose the fork's own work (the warp SH2-001 needs, the Native Stereo Fix as we use it).

Left open on purpose: joeyhodge's fork and its guard for a stale right eye. Only worth a look if eye lag is seen again.

## 2. What moves the power lines (SH2-098)

Read from the user's own game files with `wiremesh imp` and the new `matparam.py`:

- The wires' material `CableTrim_01_B_MI` is built on **`/Game/Shared/Materials/Simple/StandardRandomMovmentWS`**, whose movement comes from the function
  `FNCRandomMotionSimple` `[measured]`: the sway is in the material, as suspected, moved by place in the world and time, not by the wind settings
  (`GlobalShaderParameters` is used by the parent too; which part of it reaches the movement was not read).
- What the wires set `[measured]`:

| Name in the material | Value |
| --- | --- |
| RandomMotionAmplitud | 10 (cm) |
| RandomMotionAplituedPerAxis | 0.525, 0.519, 1.0 |
| RandomMotionNoiseSize | 2000 (cm) |
| RandomMotionSpeed | 0.25 |

  So at most about 5 cm sideways and 10 cm up and down, in waves about 20 m long: a whole wire moves nearly as one `[inferred-static]`.
- **Not known: the noise itself** (which function, how speed enters). It stands only in the compiled vertex shader. Without it our wires sway alike but not together
  with the real ones, which shows as the reflection drifting up to some 10 cm from its wire.

**Where the sway belongs now:** the hidden bars this row was written for are off (`sh2vr_nowires.txt`); the wires are painted into the
reflection (`wirepaint.cpp`). There it is cheap: at most 160 spans, each moved whole (its two ends and its sag) on the graphics card with the
time as one more number, no cost for the game thread.

**Order:** first Tefa's word on the painted lines (SH2-065: soft band, `after 2`, `runs 1`). Then the vertex shader read for the noise, then the sway.

## 3. The wire tool went online by itself: closed

`wiremesh` fetched a native unpacking library from GitHub when it had none (its reader's own habit, found today, the day the download checks came
in). Now all web access of the program is shut off in its first line; the C# unpacker that comes with the reader does the work:
a cable mesh dumped again is byte for byte the dump of 2026-12-21, in 2.5 s, and no library appeared `[measured, n=1 mesh]`.
