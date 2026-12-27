# 2026-12-27: a card timer of our own, step by step (gputimer), and unlit corner pieces; built, NOT run [SH2-163, SH2-168, SH2-169]

/pd, Fable, the Build PC, 02:20 to 02:50, while another window had the PC's one game slot. **The game was not launched and nothing
written here has been run.** Tefa: "once the darkness session finishes, please do the bounce light job as much as you can, if there is pd
work to be done while the darkness runs, please start with it now ... keep going".

Where the night stood (note 2026-12-26c): the bounce light is 45 % of the card's frame at the car park, and none of its own switches
reaches that cost; this engine version has no half-size or every-other-frame switch for it. So two things were built for b200:

## 1. `gputimer`: the card's time per drawing step `[compile-verified 2026-12-27; tests/gputimer_test.cpp, 13 checks]`

- The exe has no timer per step (the reader, 2026-12-26). Ours: the stand-ins of `cmdcount.cpp` (the command lists' function table) plus
  Direct3D clock marks (timestamp queries). Every command list is cut into segments, a new one whenever the KIND of work changes: draws
  into one picture shape (D: size, left edge, targets), compute jobs of one program (C: the pipeline object, with the first job's size as
  a hint), indirect work of one program (I). A mark at each start and at the list's close; a segment's time = the next mark of the same
  list minus its own. Once a frame the marks are copied out by a list of our own and read four frames later.
- `sh2vr_gputimer.txt` in the profile = on. Every 2 s: `sh2vr_gputimer.tsv` (kind, key, ms a frame, segments a frame, hint), biggest
  first, and one `gputimer:` log line.
- The steps have no names. `recon/2026-12-26c-breakdown/steps.py` gives them names: the table as it is against the table with one part
  switched off (A/B/A); `name_steps.py` then gives each step the narrowest part that takes it away. `steps.sh <save> [sim]` runs the lot
  (18 switches: the seven big parts, the inner size, ten parts of the bounce light and the scene's light).
- **Not established, the first run answers each:** whether marks on the game's lists are accepted at every place (a wrong place is a
  crash at once: the first minute decides; switch file away = no marks); whether the game's frame ends at the present call for every
  list (a list still open across it gives odd segments: counted and left out); what the timing itself costs (`steps.sh` reads the
  engine's card time before and after it comes on); whether the upscaler's and the injector's own work show as steps (they use the
  same list type, so they should).
- **The diagnostic that shows the DERIVATION is wrong:** the timed total far from the engine's own card time (dossier 45: 14.4 ms at
  the car park on the real headset, 11.3 on the pretend one), or the "bounce light off" table not losing about the 6.5 / 4.6 ms the
  whole-frame timer loses.

## 2. Corner pieces with an UNLIT surface (`cornermask.cpp`) `[compile-verified 2026-12-27]` [SH2-169]

- Found at the desk: the eye-corner trial of 2026-11-10 covered the view with the engine's plain cube, a LIT surface. The base pass was
  skipped behind it, the lighting steps still ran on those pixels: 18 % saved with the WHOLE view covered, 7 to 8 % with the outer
  bands. The night's table says why that was small: lighting is 8 of the card's 14.4 ms.
- `[hypothesis]` An unlit surface is skipped by the bounce light (its tiles are sorted by what is lit), the reflections and the
  shadow projection. So the same pieces with an unlit surface should save far more per covered pixel.
- Built: a line `material <the object's full name>` in `sh2vr_mask.txt` gives every piece after it that surface.
- **The test** (pretend headset first, then the real one; `breakdown.py` rows cannot do it, it is a file, not a setting): find an
  unlit surface the game has loaded (the connector: objects of class Material / MaterialInstanceConstant, their shading model);
  one block over the whole view, lit, then unlit: `gputime.py` each. If unlit takes most of the lighting's 8 ms away: the outer
  10 % and 20 % bands, then the real shape of what the lenses hide (the headset's visibility mask), then Tefa wears it.
- **What would show the idea is wrong:** the whole-view unlit block saving no more than the lit one.

## 3. For the live half (when the game slot is free)

`build.sh --deploy` (b200: steadylight, the devcvars fallback, gputimer, the corner surface), then
`bash dev-archive/recon/2026-12-26c-breakdown/steps.sh very-beginning-car-park [sim]`, `name_steps.py`, then section 2's test.
