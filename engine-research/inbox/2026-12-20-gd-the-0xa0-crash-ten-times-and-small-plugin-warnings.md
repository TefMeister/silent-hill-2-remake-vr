# 2026-12-20 Gold Digger (silent-hill-2-remake-vr): the 0xA0 crash happened ten times; small plugin warnings

Gold Digger read every shelf of this game (1,434 items: crashes 107, hands 224, logs 210, performance 667, runs 226) on
Tefa's /gd, 2026-12-20 evening. Most were repeats. What is new, one finding each:

## 1. F-487 / SH2-079: the crash at exe+0x2AE8984 (read of 0xA0) is TEN crashes, not two or three `[measured 2026-12-20]`
The game's own crash reporter folders (`%LOCALAPPDATA%/SilentHill2/Saved/Crashes/UECC-*`, never on the shelves until
today) hold 10 crashes with `EXCEPTION_ACCESS_VIOLATION reading address 0x00000000000000a0`, and every one of their
minidumps (`UEMinidump.dmp`, read with `gd.py fold <path>`) is at **SHProto-Win64-Shipping.exe+0x2AE8984**:
2026-10-31 18:52, 11-12 23:47, 11-14 00:29, 12-10 23:15, 12-10 23:18, 12-18 23:49, 12-19 00:21, 12-19 14:40,
12-19 15:46, 12-19 22:36. The board row says "at least a month old ... a second crash 2026-12-19": it is at least
seven weeks old and frequent. The row's hypothesis (connector questions during a cutscene) can now be checked against
these ten times: which ran a connector script, which were in a cutscene (each run's mod log on the `logs` shelf).
Proposed: add the count and the dates to SH2-079; a /pd read of the function at 0x2AE8984 (what object + 0xA0 is).

Also in that folder: 15 crashes reading 0xffffffffffffffff (likely dossier section 13's start crash; not re-read
here), 3 reading 0xf0, 2 D3D12RHI LowLevelFatalErrors, singles. A /pd tally of those by place is cheap now.

## 2. Tonight's real-headset quit crashed in ntdll (the 11-05 "stack-like write" kind) `[measured 2026-12-20, n=1]`
`2026-12-20_19-16-45 ... .dmp`: `0xC0000005` writing 0x4A00200FF0 in ntdll.dll+0xC63C9, Steam already unloaded, at the
console `quit` of a real-headset start where the headset slept (no VR session). Dossier "Crashes at quit" kind (2)
(2026-11-05, `[hypothesis: stack overflow]`), seen again; the address ends just below a page (0x...0FF0), which fits a
guard page. It made the game's processes linger 15+ s after `quit`.

## 3. A sleeping headset at the start = no VR session at all `[measured 2026-12-20]`
`[VR] Could not create openxr system: XR_ERROR_FORM_FACTOR_UNAVAILABLE` at 19:14:47, then the mod's `headset off` and
a flat picture. So "headset off" in the alive line on a real-headset start means the runtime had no headset; the run
gives no VR numbers. (Tool idea put in KNOWN.md: the launch helper stops and says so when it sees this line.)

## 4. Small plugin warnings (each a one-line fix) `[measured from the logs]`
- `doorpush: no usable box for ... Default__SHDoor.Door / Default__SHSlidingDoor.Door / Default__SHDoubleDoorSD.Left/RightDoor`:
  doorpush.cpp scans the classes' template objects (`Default__`) too; skip names with `Default__`.
- `call refused: EncompassesPoint: no such function on this object's class` (placelog.cpp line 70, 2026-12-18): the
  place logger's "which post-process volumes am I in" never works on this class.
- `call refused: SetAffectDistanceFieldLighting` (wiretest.cpp line 119, 2026-12-19): the power-line stand-in's call
  does not exist on its component.
- `call refused: SetVisibility: an argument does not match its parameter` (2026-12-09 21:13, n=1): which module is not
  in the line; worth a look if it comes back.

## 5. Nothing new on: hands (Ghost Hand reports: the game's hand trails the controller by one frame, once two), runs
(the crash reporter starts above), performance (bad minutes only at loads on 2026-12-03).
