# 2026-12-31, /pd (Fable, no game run): the bounce light's pictures, the far-light store, and who takes the game mode; b222 built, not installed

[ID SH2-082], [ID SH2-091], [ID SH2-145]. Desk work on the game's program file after note 2026-12-30 (sections 9 and 18) and note 2026-12-28c (section 8).
**The game was not launched; nothing here has been run.** b221 is still what is installed. b222 is built and kept as a numbered build, not installed.
Addresses are exe VAs (base 0x140000000). Tools and outlines: `dev-archive/recon/2026-12-31-bounce-light/` (`names.py`, `fn.py`, `sites.py`, `outlines.txt`).

## 1. Every picture the bounce light makes, and whether it is wiped `[inferred-static 2026-12-31]`

The bounce light (Lumen's screen probe gather) is the function 0x14359EC40, once for each eye, and seven functions it calls. Between them they make about thirty pictures
for each eye and frame (`sites.py` lists the making calls, `outlines.txt` each function's passes in order).

| group | pictures | made in | wiped by the engine at their making? |
| --- | --- | --- | --- |
| full-size, final | `DiffuseIndirect`, `BackfaceDiffuseIndirect`, `RoughSpecularIndirect`, `ScreenBentNormal` | 0x14359EC40 (0x1435A1AAE, 1B6C, 1BF8, 1940) | **no** |
| full-size, the time blend | the same three again, `NumHistoryFramesAccumulated`, `FastUpdateMode` | 0x1435A8D00 (8F46, 8F6B, 8FBE, 9034, 9050) | **no** |
| probe sheets | `ScreenProbeSceneDepth`, `...WorldNormal`, `...WorldSpeed`, `...TranslatedWorldPosition`, `ScreenTileAdaptiveProbeIndices`; `ScreenProbeRadiance`, `...HitDistance`, `...TraceMoving`, `...Moving`, `...TemporallyFilteredRadiance`, `...RadianceWithLightsInjected`, `...RadianceSHAmbient`, `...SHDirectional`, `...IrradianceWithBorder`, `...FilteredRadianceWithBorder` | 0x14359EC40, 0x14354B2B0 | **no** |
| probe sheets | `ScreenTileAdaptiveProbeHeader` | 0x14359FB16 | yes, at once (0x14359FBA5, the engine's whole-number wipe 0x144029F90) |
| trace side | `TraceRadiance`, `TraceHit` | 0x1435A1667, 0x1435A1733 | not at the making; the trace function 0x1435A7F10 has a pass named "ClearTraces %ux%u" (taken to be theirs by its name; its body was not read) |
| trace side | `BRDFProbabilityDensityFunction`, `LightingProbabilityDensityFunction`, `RayInfosForTracing`, `TileClassificationModes` | 0x1435928A0, 0x143592D50, 0x14359ACC0 | **no** |
| the early way out | `RoughSpecularIndirect` at 0x14359EDCE (only when the bounce light is off for the view) | 0x14359EC40 | yes (0x14359EE22, the engine's float wipe 0x144029F70) |

The engine's whole-picture wipe the reflections use (0x1440290C0) is not called anywhere in these functions.

## 2. How much of each picture is filled `[inferred-static 2026-12-31]`

- **Every full-size picture is as large as the whole two-eye picture** (the size comes from the scene pictures' size, 0x1435A8D96 and 0x14359AE68), and one eye's passes cover only that eye's own rectangle (view + 0x2478 .. 0x2484):
  - the time blend is ONE pass over the whole rectangle, not tile by tile: "TemporalReprojection(%ux%u)", rectangle / 8 rounded up (0x143586977 .. 0x1435869A3);
  - the three final pictures are filled in two steps: a marking pass over the rectangle in 8 x 8 tiles (0x14359AE24 .. AE64), which is handed write handles to all
    three pictures (0x14359AF4B, AF7F, AFB5), then the "Integrate" passes over lists of tiles, one list for each tile class.
- **Every probe sheet is as wide as the two-eye picture would need** (0x14359EFFF .. F042: the size from the scene pictures' size divided by the probe spacing), and an eye's
  probes start at column 0 (0x14359EF99 .. EFF7: the eye's own count from its rectangle). So about half of each sheet is never written, plus the rows for adaptive
  probes beyond the number placed in that frame.
- So, unlike the reflections (note 2026-12-19g), **inside an eye's own rectangle nothing is left out**: the reflections ran over a list of reflecting tiles only; the
  bounce light's last step is a pass over the whole rectangle.

## 3. The two looks into the past are clamped to the eye's own rectangle `[inferred-static 2026-12-31]`

- The time blend (0x143586180) hands its shader the past picture's rectangle as numbers: left and top edge + 0.5, right and bottom edge - 1.0, each divided by the
  picture's size (0x143586660 .. 0x14358671E; the constants 0x145E71F64 = 0.5 and 0x145E71F68 = 1.0 read from the file). The rectangle is the one stored with the past
  pictures in the eye's record (record + 0x1230; its pictures at + 0x1250 .. + 0x1270; the settings it was made with at + 0x12D0 .. + 0x12E0).
- The step that aims new rays by last frame's light (0x143592D50, "ComputeLightingPDF") does the same for the past probe sheets: + 0.5 and - 0.5 (0x1435930F8 .. 0x1435931B6),
  rectangle at record + 0x1290, pictures at + 0x12B0, + 0x12B8, + 0x12C8.
- The past is thrown away whole when the view was cut, when the size changed, or when one of five settings changed since (0x1435A8DC7 .. 0x1435A8E93).

## 4. What this answers, and what it cannot

- **The question of note 2026-12-30 section 18 ("pictures the engine never wipes and only fills in part, as the reflections did?"): yes to "never wiped", no to "filled
  in part" inside the eye's own rectangle.** Leftovers lie only where an eye has no business: the other eye's half of the full-size pictures, the unused half and the
  unplaced rows of the probe sheets. The reading found no step that must read there.
- **Not established, and not readable from the program file: what the shaders do with those numbers.** The shaders lie in the game's shader archive, not in the exe.
  Three places could still read leftovers: a neighbour look across the seam between the eyes (a few pixels at the left eye's right edge and the right eye's left
  edge); adaptive probes (they sit on edges: beams, shelf edges, the edges of the gap, which is where Tefa's white dots are); the marking pass (that it writes
  nought where there is nothing to light is taken from the engine's public source from memory `[hypothesis]`; the write handles prove only that it writes).
- The white dots and the wrong first light of wall that has just come into view are therefore not explained by this reading and not ruled out by it. The wrong first
  light also has a plain reading with no leftovers at all: where the past is thrown away for a pixel, this frame's own noisy answer stands alone until the memory fills.

## 5. b222: `bouncewipe`, the wipe as a switch file, off `[compile-verified 2026-12-31; bouncewipe_test 38 of 38; never run]`

`native/src/bouncewipe.cpp/.h`, `bouncewipe_kind.h`, `bouncewipe_sites.h` (made by `sites.py` from the program file). Pattern: `reflwipe.cpp`, with two differences:
- the wipe goes through a write handle (0x140FB1320, then the float wipe 0x144029F70 or the whole-number wipe 0x144029F90, by the picture's number format), the way the
  engine itself wipes its adaptive probes' header, so **no description is changed** (reflwipe sets a "can be drawn to" bit);
- the stand-in knows a picture by where its name lies in the program, so one stand-in serves all thirty calls. A format it was not written for is left alone and named.
- `sh2vr_bouncewipe.txt`: 1 = the nine full-size pictures, 2 = also the fifteen probe sheets, 3 = also the six trace-side pictures; 0 or no file = every call put back.
- The log's own proof: one line a picture the first time it is made while on (name, size, format, which wipe), and a count line every 30 s.
- The test caught a real fault while it was written: the handle request's 32-bit nought sits at + 2 (0x14359EDFF), where the compiler had moved it to + 4. Packed now.

**What the first run has to show (own run, headset on the desk, `shimeyes.py`, `shimrun.py`, the dots count):**
1. the picture lines: every full-size picture reads the two-eye size (that is section 2's claim, proven or not by the log itself);
2. level 1, 2, 3 against off, three rounds each: white dots at the garage gap, wall after the door, the seam between the eyes. A change = leftovers ARE read, and the
   level says in which group. No change at level 3 = the bounce light reads no leftovers: SH2-082 is then the memory and its threshold alone (section 18's two suspects);
3. card time with and without (thirty small wipes more for each eye and frame).

## 6. The far-light store: where it is kept, who reaches it, which step fills it last (SH2-091) `[inferred-static 2026-12-31]`

- An eye's far-light store (Lumen's radiance cache) is **0x80 bytes inside that eye's record**, at record + 0x1348; a second store of the same kind, the see-through
  things' own, at + 0x13C8. Layout: grids' list + 0x00 (0x80 bytes a grid), world extent + 0x10, distribution + 0x14, the lookup picture + 0x18, four atlases
  + 0x20 .. + 0x40 (its last one the depth atlas), six lists + 0x48 .. + 0x70 (0x143514E80 .. 0x143515029 write all of them).
- **Nothing points at a store.** Five places add the number to the record's address themselves: the bounce light (0x1435A0D65 and 0x1435A0E51), the see-through
  lighting (0x14358A16B, function 0x143589F70), the other bounce-light method that this game does not use (0x1434CB545 / B682, "LumenIrradianceFieldGather"), and two
  debug views (0x1435ACB9D, 0x1435FB913 / B908). Four other hits of the same number are other objects (hair lighting, scene upload, card capture, post processing: not read further).
- The first three put the address into a LIST (an entry = the store, and where this frame's lookup values go) and hand it to ONE update routine, 0x14350E0A0
  ("UpdateRadianceCaches", three callers: 0x1435A0EF4, 0x14358A1F5, 0x1434CB6FF). **The list is the handle for sharing.**
- **Which step fills it last:** the update itself, and it gives its new pictures and lists back to the store AT ONCE, while the frame is still being set up
  (0x143FE4540 / 0x143FE45B0 make each one a kept object and return it; the store's fields are written right behind each call). So a second update of the same store
  in the same frame goes on from where the first stopped. The lookup picture is made new every frame (0x14350EA13); the atlases are reused in place when their size fits.
- **The grids are placed around the eye in one small routine**, 0x14350DD20 (one caller, 0x14350E293): the eye's position from view + 0xA68 (three doubles), divided by
  the cell size, rounded down, times the cell size. Two eyes 6.4 cm apart land on the same cells nearly always; at a cell border they do not.
- **Entries are stamped with the eye record's OWN frame count** (record + 0x5E8; 0x14350F810, 0x1435104D2, 0x143510E0A), not the game's.
- Corrects note 2026-12-28c section 8, "the second eye reads the first one's": a second eye that only READS the first eye's store would lack every entry for what only it
  sees (each eye sees a wedge at its outer side that the other never sees), because entries are made for what the updating eye's own probes ask for `[inferred-static]`.
  Both eyes have to mark into the one store.

## 7. b222: `farshare`, one far-light store for both eyes, as a switch file, off `[compile-verified 2026-12-31; farshare_test 20 of 20; never run]`

`native/src/farshare.cpp/.h`, `farshare_core.h`. Pattern: `lightshare.cpp`, but by the list instead of a pointer.
- At the update's three calls our stand-in goes through the list first: every store of the RIGHT eye's record becomes the same store of the LEFT eye's record.
- At the one call that places the grids: a store already placed in this frame keeps its grids (so the right eye does not move them by 6.4 cm).
- Only while both eye records are there, are the kind this was written for (lightshare's own checks), and count frames alike (one frame of slack); otherwise it says why.
- `sh2vr_farshare.txt`: 1 = the main store, 2 = also the see-through things' store; 0 or no file = off, and the right eye's own store is refreshed on the way back.
- Why it should cure SH2-091: with the far-light budget at 0 (ours since b210) a value is traced once and kept; in one store both eyes read the same number.
- **Not known, for the first run:** whether the left eye's store has room for what both eyes need; the last cells at each grid's edge; what it costs or saves; whether the
  records really count frames alike in play (the log's line says both counts every 10 s).

**The first run (own run, pretend headset or the headset on the desk, the flower shop corner pane of note 2026-12-28c: James at (3910, 50083), yaw -38):** off / 1 / 2 / off,
`eyediff.py` on the pane: 65 / 77 becomes level = the cure; far light missing at one side of the right eye = the store is too small or the wedge is not marked;
a crash at the switch = the list's layout is not what was read (the stand-in is the first suspect).

## 8. The crash at the clean-up (SH2-145): what was read `[inferred-static 2026-12-31]`

- The third crash place of 2026-12-30 (0x142A7EF85, reads + 0x3B0): the rain part asks 0x1429E0FD0 for the game mode and uses the answer untested. That question is
  NOT one of the two that `volumeguard` and `modeguard` stand at (0x142AE8D50: 4 callers; 0x142AE8D70: 9 callers). Standing at each user does not end.
- Its chain (note 2026-12-30 section 9) by function: 0x142A7EEF0 <- 0x142A7FCC0 <- 0x142AB0980 <- five functions at 0x140B8CEF0 .. 0x140B8F720 <- **0x142AB63B0** <- the engine.
  0x142AB63B0 is James's own tick: the engine's tick for him (0x144967990), then fifteen of his parts one after the other by each part's own tick (his object + 0x128 ..
  + 0x198, table entry + 0x2C8). It stands in exactly one function table (exe + 0x66A2E30).
- The first two crash places lie under 0x142AFCD80 (notes 2026-12-25b, 2026-12-29): the tick of a part that ticks its own list of sub-parts; it begins with the same
  engine tick and stands in eleven function tables.
- **Who marks the game mode for removal cannot be read from the file**: a clean-up empties the world's game mode field only for an object that was removed before, and
  which caller removed one particular object is a fact of the run, not of the program.
- **A suspect in our own code `[hypothesis]`:** eleven places removed "their" actor by a bare address after asking only `ue::alive`, which `ue.h` itself describes as "ANY
  object at that address" (hands.cpp, ik.cpp, newgun.cpp twice, places_enemy.cpp four times, places_item.cpp twice, places_mark.cpp). After a load the old actor is gone
  and its address can belong to another object; whatever lives there is then removed, and a removed game mode is exactly what the next clean-up takes out of the world.
  hands.cpp and ik.cpp have done this since 2026-10-23 (the repo's history), the pack's `controllers.lua` does the same; the crash is known since 2026-12-19 (F-487).
  The same kind of fault has crashed this game twice before (a kept address after a load: shadows.cpp F-782, the ammo counter F-599; ENGINE-DOSSIER 49). It fits "the FIRST
  clean-up after James came into play" and "not always". Against it: an address is reused only by an object of about the same size, and our plain helper actors are
  much smaller than a game mode. Not proven either way: b222 is built to say.

## 9. b222: `modewatch` and `tickguard`, both on `[compile-verified 2026-12-31; tickguard_test 11 of 11; never run]`

- `ue::destroy_actor(actor, who)` (`ue.h`): the ONE way our code removes an actor now (all eleven places). A game mode, a game state or a player controller is refused and
  said ("REFUSED: hands.cpp wanted to remove ..."); every other removal is remembered for the lines below.
- `modewatch.cpp`: a hook on the game's scripted actor removal (`Actor.K2_DestroyActor`: the pack's Lua and every blueprint): a game mode coming through it is refused and
  said, with the thread and where the call came from (file name + offset, 12 steps). And every frame the world's game mode is looked at: the moment it is marked for removal
  (flag word 0x60000000: the engine's public headers, from memory; the line prints the whole word) or the field is empty is said, with that frame's removals.
- `tickguard.cpp`: the twelve table entries (James's tick, the parts tick) point at stand-ins: the world has a game mode = the game's tick, untouched; none = the tick is
  left out for that frame and counted. James stands still, the game does not fall, and a save can be loaded. It does not bring the game mode back.
- Off files: `sh2vr_nomodewatch.txt`, `sh2vr_notickguard.txt`. Every entry and call is checked against what it was found with before one byte is written.

**What the next crash-time log says, and what each outcome means:**

| the log shows | meaning |
| --- | --- |
| "modewatch: REFUSED: <our file> wanted to remove ..." | it was us: the kept address was another object's. The cure is in (refused); then give each of those places a kept name (`ue::Held`) |
| "modewatch: REFUSED: a script asked to remove ..." with a chain through the Lua file | the pack's script: the same fault there |
| "THE GAME MODE ... IS MARKED FOR REMOVAL" with no REFUSED line | the game's own compiled code removes it: read that frame's place line and what the game did there |
| "THE WORLD'S GAME MODE FIELD IS EMPTY ... NOT seen marked before" | it was not removed but taken out another way: the clean-up itself is the next thing to read |
| "tickguard: n tick(s) left out" and no crash | the higher guard held; the cause is one of the lines above |

## 10. Not established

- Everything in sections 5, 7 and 9 is built and tested as far as a test without the game can go, and has never run in the game.
- Section 2's "the marking pass writes nought where nothing is lit" `[hypothesis]`; section 9's flag bits `[hypothesis]` (both from the engine's public source, from memory).
- That the left eye's view is always worked before the right eye's (farshare works either way round; the grids then follow whichever came first).
- Whether skipping James's tick for good, once the game mode is gone, leaves the pause menu usable for loading a save.
