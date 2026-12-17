# Board tidy plan for Silent Hill 2 VR (2026-12-17, the /lm reader)

From: the background reader of the 2026-12-17 /lm session. Read only: nothing launched, nothing built, no existing
file changed. For: the board's owner, to apply with Tefa's word.

Read: `~/claude-memory/status/silent-hill-2-remake-vr.md` (the OPEN block, board lines 96 to 276),
`~/claude-memory/feature-ids.md`, `~/claude-memory/FAULTS.md`, `~/claude-memory/next/silent-hill-2-remake-vr.md`,
the modding notes of 2026-12-04 to 2026-12-17 in full or by their Tefa quotes, the 11 inbox notes, the dossier's
section list. NOT read in full: the notes before 2026-12-04 (only searched by keyword), so an older answer of Tefa's
may exist that this plan does not quote.

How to read a line: `L<board line>` + the row's first words + ID + verdict. Tags: **[read]** = read in the file named;
**[inferred]** = my conclusion from two things read. "Parked" = the frame warp is parked on Tefa's word of 2026-12-04
(board L156), so the row cannot be tested until it comes back; it is said beside the verdict, not instead of it.
Only Tefa's own words count as an answer; a measurement or a log line never does.

**The count [read, counted by script]:** 151 rows carry a gate tag: 83 `[VR USER]`, 1 `[VR CLAUDE]`, 3 `[USER]`,
39 `[FLAT]`, 25 `[PD]` (plus 5 `✅` rows, one `📜` row and one `⏸` row that sit inside the block).
**The verdicts below, by each row's FIRST verdict, test rows (126):** ANSWERED 27, OVERTAKEN 34, STALE FACT 24,
STILL OPEN 41 (8 of them parked with the warp). **So 85 of the 126 test rows can leave the block on Tefa's
word**; several of them leave one small unanswered piece behind, named in their line.

## 1. Test rows

### The top of the block (2026-12-09 to 12-17)

- L97 `[FLAT]` "THE DOUBLE PICTURE CLEARED ON A LIGHTING RESET, ONCE" SH2-045: **STILL OPEN**, the newest row of the feature [read].
- L98 `[VR USER]` "THE DOUBLE PICTURE, THE SECOND TRY" SH2-045: **STILL OPEN**, the two-minute headset half of L97 [read].
- L99 `[FLAT]` "THE POP-IN IS A LOADING HITCH, NOT THE PUDDLES" SH2-064 SH2-015: **STILL OPEN**, newest [read].
- L100 `[VR USER]` "THE ARMORY WITHOUT MOVING SHADOWS, TEFA'S FIRST WORD" SH2-048: **STILL OPEN**; his first word is in ("not the worst ... another time, let's measure the impact of that", note 2026-12-17 §3), the on/off look is owed [read].
- L114 `[VR USER]` "A REAL SAVING, ABOUT 1 ms AT THE ARMORY: FIXED LAMPS" SH2-048: **OVERTAKEN** by L100 (same test, b087); keep its numbers in the note 2026-12-10c/d [read].
- L115 `[VR USER]` "THE WORKER WAY: PAYS INDOORS, LOSES OUTDOORS" SH2-049: **STILL OPEN** for the one test left (armory and street on his usual preset); his first word is in: "it felt smoother! but maybe it's just wishful thinking", "no flickers" (note 2026-12-11 §6) [read]. The row is 3,500 characters of history: cut to the test.
- L116 `[FLAT]` "WHY THE WORKER WAY LOSES OUTDOORS" SH2-049: **STILL OPEN** (prompt C of 2026-12-11, not run) [read].
- L117 `[VR USER]` "THINGS POPPING IN WHILE RUNNING: THREE CHANGES IN, UNWORN" SH2-064: **ANSWERED**: "puddles still pop in late from time to time, but less than before, but i'm not 100% sure about that"; then "it's not the puddles, and there is no change at all, it is parts of the road where the whole game just like stutters" (note 2026-12-17 §2). L99 carries it on. Whether he keeps changes (b) and (c) is not in his words [read].
- L122 `[FLAT]` "JAMES WAS KILLED STANDING STILL IN SAVE SLOT 0" (no ID): **STALE FACT** as a test row: it is a caution, and its cure is built (runs stop when his health drops, saves named: note 2026-12-10d, 2026-12-10e §1). Keep one line in the game's KNOWN.md, not on the board [read].
- L125 `[VR USER]` "b078 INSTALLED AND WORN: VAULTS, SQUEEZES AND CRAWLS RIDE" SH2-008: **ANSWERED** for the ride: "the vaults are really good now!", look-turn "yes all good" (note 2026-12-10). What is left (move's end, crawl height, cutscene's end, a memory spot) is L126 [read].
- L126 `[FLAT]` "THE POLISH TEFA ASKED FOR ON b078" SH2-008: **STILL OPEN**, newest (prompt A of 2026-12-10, not run) [read]. Add the never-run memory spot here.
- L127 `[VR USER]` "THE DOUBLE PICTURE STILL COMES AND GOES" SH2-045 SH2-042: **OVERTAKEN** by L97/L98 [read].
- L128 `[VR USER]` "THE DOUBLE PICTURE IS NOT DLSS" SH2-045 SH2-017 SH2-042: **ANSWERED**: which eye: "right eye holds it"; the shared-map check: "looks the same" (note 2026-12-17 §1). Its two force-update checks were not run; L97's reset replaces them [read].
- L129 `[VR USER]` "THE RESTROOM MIRROR IN THE LEFT EYE SHOWS A PICTURE" SH2-046: **STILL OPEN** (held; still item 5 of prompt B) [read]. Same family as L218 (SH2-010): keep both, cross-name them [inferred].
- L130 `[VR USER]` "b060 INSTALLED, UNWORN" SH2-008/040/035/036/042: **OVERTAKEN**: b060 was worn 2026-12-05 (note 2026-12-05c, first line) and every part has its own newer row (L125, L138, L132, L137, L97) [read].
- L132 `[VR USER]` "THE PUDDLES: BOTH EYES THE SAME, DULLER REFLECTION, ASKED FOR" SH2-035: **ANSWERED** for the look: "the puddles we have settled on to have the low quality dark shapes" (note 2026-12-06, first line). "Both eyes the same?" has no word of his [read].
- L133 `[VR USER]` "b066 INSTALLED: ENEMY GRABS OFF FOR THE ORDINARY ENEMIES" SH2-043: **STILL OPEN** (item 4 of prompt B; no word of his since b066) [read].
- L134 `[VR USER]` "THE GAME MUST NEVER TAKE THE CAMERA IN VR" SH2-008: **OVERTAKEN** by L125/L126 (b078 worn) [read].
- L135 `[VR USER]` "THE FRAME RATE IS UNDER 72 ON TEFA'S PRESET WITH b059" SH2-042: **OVERTAKEN** by the frame-rate rows L115/L116; newest word: "i tried it on medium too, and that works great, just needs that little more push to be a consistent 72fps" (note 2026-12-11 §6). Wrong ID: this is SH2-035, not SH2-042 [read].
- L136 `[VR USER]` "b058 INSTALLED, UNWORN: THE DOUBLE PICTURE CURED BY UEVR'S NATIVE STEREO FIX" SH2-042/017/038/041: **STALE FACT**: the stereo fix has started OFF since b061 on his word ("switch off the native stereo fix to start automatically", note 2026-12-05c) and the double picture is not cured (L97). Still unanswered inside it: the flashlight's body and beam after a new take (SH2-038) and the ammo counter's new place (SH2-041): move those two into one short row [read].
- L137 `[VR USER]` "EACH EYE'S PICTURE HAS DARKER CORNERS" SH2-036: **STILL OPEN** (no word of his). Wrong ID: SH2-036 is the red damage edge; the lens vignette needs a new ID [read].
- L138 `[VR USER]` "HEALTH ITEMS AND MELEE, TEFA'S ASKS" SH2-040: **STILL OPEN**. The syringe was used in play on 2026-12-17 by the log (note 2026-12-17 §6) but "Tefa was not asked": a log line is not his word [read].
- L141 `[VR USER]` "THE HAND COMES THROUGH THE SLEEVE WHEN THE CONTROLLER IS TILTED" SH2-034: **STILL OPEN** (item 2 of prompt B) [read].
- L153 `[VR USER]` "b064 INSTALLED: BOTH EYES SHARE ONE BLOCKING MAP BY DEFAULT" SH2-035: **OVERTAKEN** by L154 (the row says so itself) [read].
- L154 `[VR USER]` "b065 INSTALLED, PROVEN ON THE PRETEND HEADSET: THE TOWN IS LIT" SH2-035: **STILL OPEN** (both eyes the same after a load: item 5 of prompt B, no word of his) [read].

### 2026-12-03 to 12-05

- L142 `[VR USER]` "b049 (in b050): OUR OWN WHAT MOVES PICTURE" SH2-001: **STILL OPEN**, parked [read].
- L143 `[FLAT]` "THE GRADED BAR (10th number 4) AGAINST THE HARD LINE" SH2-001: **STILL OPEN**, parked [read].
- L144 `[VR USER]` "(CORRECTED 2026-12-04 ...) b057 INSTALLED, UNWORN" SH2-042/036/035: **STALE FACT**: it says the double picture is the DLSS ghost; note 2026-12-05d disproved that and note 2026-12-17 §1 puts it in the right eye's own picture. Its other two questions are answered: the puddle ("i would like that please", board L132) and the option names ("it was something vignette for both damage and splatter", note 2026-12-04e §3) [read].
- L145 `[VR USER]` "b056 INSTALLED, UNWORN: THE AMMO COUNTER ON THE RIGHT SIDE" SH2-041/037/035: **OVERTAKEN** by L136 for the counter (he moved it: "pulled back about 5cm, up 3cm and to the right 4 cm", note 2026-12-04f; unseen after). The fog pairs are **ANSWERED**: 96 slices "feels smoother, fog looks the same, maybe lines a bit more noticable" (note 2026-12-05c) [read].
- L146 `[VR USER]` "b055 INSTALLED, UNWORN: WHY THE BUTTONS CHANGED" SH2-037/038/039/040: **ANSWERED**: pause + X twice, dodge and flashlight after, run on the stick click: "all good"; menu tap / hold good; the beam "looks good"; LT rule "hand or shoulder spot please" (note 2026-12-04f). Left, one line: X in a cutscene, the inventory, a puzzle screen (SH2-037) [read].
- L147 `[VR USER]` "b054 INSTALLED, UNWORN: THE BUTTONS THAT CHANGED" SH2-037/040: **OVERTAKEN** by L146 (b055) and L138 [read].
- L148 `[VR USER]` "b053 INSTALLED, UNWORN: THE FOG'S LINES PASS RUNS AGAIN" SH2-033: **ANSWERED**: the fog "looks really good, there are still faint lines to be seen but that is ok as it is" (2026-12-05, quoted in board L135); slices 96 as L145. Not asked: Virtual Desktop's 10-bit colour [read].
- L149 `[VR USER]` "b052 WORN: INDOORS RIGHT AND AT 72; THE STREET IS NOT" SH2-035: **ANSWERED**: the preset comparison was done 2026-12-05: Ultra not smooth, High "performs the same i think", Medium "still less than 72fps" (note 2026-12-05c table). The door walk and the flashlight near a monster were never asked [read].
- L150 `[VR USER]` "NOTHING IS LEFT TO SWITCH OFF FOR FREE; THREE THINGS" SH2-035: **ANSWERED** for 2 of 3 (fog slices and Medium, as L145 / L149). The lamps' reach x3 has no word of his; L114 says it stays at 3 [read].
- L157 `[VR USER]` "THE HAND GOING DARK: ON THE SIMULATOR IT IS A ONE-TICK JUMP" SH2-001: **STILL OPEN**, parked [read].
- L159 `[FLAT]` "THE ENEMY'S OUTLINE IN THE FOG: A RIG EXISTS" SH2-001: **STILL OPEN**, parked [read].
- L160 `[VR USER]` "WEAR b047 (= b046 plus the start fix)" SH2-001 SH2-033: **OVERTAKEN** by L142 (b049/b050, same warp questions) and by L148 for the fog [read]. Parked.

### 2026-11-19 to 11-25

- L161 `[FLAT]` "MOVING THINGS SHIMMER THROUGH THE FOG, AND THE HAND GOES DARK" SH2-001: **OVERTAKEN** by L142, L157, L159 (the b048-b051 work was built for exactly this) [read]. Parked.
- L162 `[FLAT]` "THE GAME'S HURT RED AT THE PICTURE'S EDGE IS SHOWN" (no ID): **OVERTAKEN** by the `[PD]` row L151 (SH2-036, same job, newer facts) [read].
- L163 `[FLAT]` "TRAVERSAL STUTTERS RUNNING AROUND THE TOWN, WITH 21 SACRAMENTS ON" SH2-015: **OVERTAKEN** by L99 (the same hitches, on b087, with the next step written) [read].
- L164 `[FLAT]` "THE LINES AROUND THE HANDS, DESCRIBED" SH2-001: **ANSWERED**: its next step (b045) was built and worn: the ghost beside the hands "definitely noticably weaker", the dotted arcs "weaker, nearly gone" (quoted in board L160) [read]. Parked.
- L165 `[FLAT]` "ONE EYE SEES A PUDDLE BRIGHTER THAN THE OTHER" SH2-033: **ANSWERED**: the right-eye fix closed on his word ("13 yes 14 played for some time, still good!", board L131) and the puddles settled (L132) [read].
- L166 `[FLAT]` "DOUBLE DOORS: PUSHING ONE LEAF OPENS THE OTHER" (no ID): **STILL OPEN**, never looked at [read].
- L167 `[FLAT]` "b044 WORN (Tefa 2026-11-22 22:07): THE HAND PASS IN MODE 3" SH2-001: **ANSWERED** (it IS his answer to L168; the pasted hands are off in mode 3 for good, board L160) [read]. Parked.
- L168 `[VR USER]` "WEAR b044: THE HANDS' FINE LINES AND THE FOG'S CONTOUR LINES" SH2-001 SH2-033: **ANSWERED**: "i can still see the fog lines and the contours around hands, like nothing changed"; "hands are very framey" (board L167) [read].
- L169 `[FLAT]` "THE HAND PASS'S COST AND ITS LEFTOVERS" SH2-001: **STALE FACT**: the pasted hands it wants to cost are off in mode 3 for good (board L160) [read].
- L170 `[VR USER]` "WEAR b041, THE MILESTONE" SH2-033 SH2-001: **ANSWERED** / **OVERTAKEN**: he wore mode 3 ("dome jitter gone", "hands do need work") and then b044, b045 (L167, L160) [read].
- L171 `[FLAT]` "THE HANDS IN MODE 3 (same note): our hand pass draws nothing" SH2-001: **ANSWERED**: "stays until his word", and his word came (L167) [read].
- L172 `[FLAT]` "THE SHIMMER ON FINE PATTERNS: THE GRATE AND THE PUDDLES" SH2-033: **STILL OPEN**: measured, not cured; the warp part is parked. New on 2026-12-17 without the warp: "this grainy shimmer throughout the game world ... almost glittery sparkle" (note 2026-12-17 §2, seen with a test setting on; whether it was there before was not asked) [read].
- L173 `[FLAT]` "THE START FIX IS IN b047, CHECK IT AT THE NEXT START" SH2-032: **STALE FACT**: the Ghosting Fix is off in the build now (board L127) and a start crash still comes at another place (inside UEVR's stereo hook, twice on 2026-12-10, note 2026-12-11 §2; "the known occasional start crash" on 2026-12-17). The row to keep is one "start crash today" row [read].
- L174 `[FLAT]` "THE FOG: curvy lines and denser/more high quality" SH2-033: **ANSWERED**: "magnificent work on the eye fix and the fog looks really good" (2026-12-05, board L131) [read].
- L175 `[VR USER]` "WEAR b040: THE TOWN'S FOG AND LIGHT BACK" SH2-033: **OVERTAKEN** (b041 to b087 worn since; brightness "correct" on b040 with mode 3, board L170). The hair shadow has no word of his [read].
- L176 `[FLAT]` "POINTS 1 AND 3: THE WARP AND SIDEWAYS MOVES NEAR A WALL" SH2-033 SH2-001: **STALE FACT**: it says the reader's files are "NOT yet folded into the dossier"; the dossier's sections 19, 20, 21, 22, 23 are those files, folded. And the dome is **ANSWERED**: "dome jitter gone" in mode 3 (board L170) [read].
- L177 `[VR USER]` "WEAR b038: NO START CRASH, THE GHOSTING FIX ON BY ITSELF" SH2-032/015/001: **OVERTAKEN** (many builds worn since) and **STALE FACT** (the Ghosting Fix is no longer switched on) [read].
- L178 `[FLAT]` "XR-TAPE, FIRST RUN ON THIS GAME" (no ID): **STILL OPEN**, never run [read].
- L179 `[USER]` "THE OPTIMIZER'S FIRST REAL-HEADSET TOUR" SH2-015: **ANSWERED** for its question (the four changes): "ray tracing off for good yes, we build it around rt off" (2026-11-22, board L177); the corner shading: "yeah that has to stay on" (note 2026-12-05c). The armory rerun is overtaken by the December armory work [read].
- L180 `[VR USER]` "TUNE-O-MATIC ON THIS GAME" SH2-015: **STALE FACT**: Tune-o-matiC became The Optimizer on 2026-11-21 (board L140 history) and its first runs are L179 [read].
- L181 `[FLAT]` "THE START CRASH, COUNT" (no ID): **STILL OPEN** as the counter, but it stops at 2026-11-22; the newer crashes are only in notes. Merge with L173 into one row [read].
- L182 `[VR USER]` "WEAR b033: THE LONG GUN NO LONGER CURLS UP" SH2-002 SH2-001: **STILL OPEN** for the long gun (no word of his found since 2026-11-19) [read; older notes only searched].
- L183 `[USER]` "QUESTIONS FOR TEFA (2026-11-19, /lm)" SH2-003: **STILL OPEN** for (1) James moving off. (4) the layout page is overtaken by the whole-layout note 2026-12-04b. (2) DLSS and (3) the five ideas: no answer found in the notes read [read].
- L184 `[FLAT]` "LEFT FOR THE SIMULATOR (2026-11-19, /lm)" (no ID): **STALE FACT** in part: (5) "start from save N" is done (named saves, note 2026-12-10d/e); (2) is L181. (1), (3), (4) are still open: split by ID (section 3) [read].
- L186 `[VR USER]` "WEAR b029: THE MEDICINE, THE BACK SPOTS, THE PUMP WITH LT" SH2-005 SH2-006: **STALE FACT**: the medicine is at the left hip and the melee weapon at the right back since 2026-12-04 (note 2026-12-04b). Only the pump with LT is still untested: one line under SH2-006 [read].
- L187 `[VR USER]` "WEAPONS AND HANDS AT THE HEADSET'S RATE: b032 WORN" SH2-001: **STILL OPEN** (the trail on quick waves), parked [read].
- L188 `[VR USER]` "A TWO-HANDED GUN CURLS UP ON ITS OWN" SH2-002: **OVERTAKEN** by L182 [read].
- L189 `[USER]` "JAMES MOVES OFF" SH2-003: **OVERTAKEN** by L183 item 1 (the same question) [read].
- L190 `[VR USER]` "THE HANDS AND GUN JITTER NOW AND THEN" SH2-001: **OVERTAKEN** by L182 (b033 holds its fix) [read]. Parked.
- L191 `[FLAT]` "LOWERING DLSS TO BALANCED IN THE GAME'S MENU CLOSED THE GAME" SH2-019: **STILL OPEN**; it happened with the warp on, so parked unless it is tried without the warp [read].
- L192 `[FLAT]` "THE TICK QUESTION ON A BIGGER PICTURE" SH2-001: **STALE FACT**: "only if Tefa's wear leaves it open": he wore b032 ("it felt pretty damn good honestly!", board L187) and the pasted hands went off after [read].

### 2026-11-10 to 11-16

- L193 `[FLAT]` "THE GAME CRASHED AFTER THE SECOND CUTSCENE" SH2-019: **STILL OPEN**, parked (warp on at the time) [read].
- L194 `[FLAT]` "b028: CHECKED: the right stick click = the dodge" SH2-022: **ANSWERED** for (1): the menu button's tap / hold was rebuilt in b055 and he passed it (note 2026-12-04f: tap = inventory, hold = pause, good). (2) the smoothing proof line is still open [read].
- L195 `[VR USER]` "WEAR b028: WEAPON SMOOTHING, THE MAP AT THE LEFT BACK" SH2-007/005/004: **ANSWERED** in part: he wore b028 on 2026-11-16: "(6) the menu button pauses: yes", "(10) not really, this is really good wip" (board L283). No word of his on the smoothing or the shotgun's fingers was found; the map spot has moved since [read].
- L196 `[FLAT]` "WARP: THE HANDS AND WEAPONS NO LONGER JUMP; WHAT IS LEFT" SH2-001: **OVERTAKEN** by L187 (b030-b032) [read]. Parked.
- L197 `[VR USER]` "72 A SECOND, SOLID, WITH THE WARP" SH2-015: **STALE FACT**: the warp is parked; 72 is now chased without it (SH2-035, SH2-049) [read].
- L199 `[VR USER]` "EVERYTHING THE GAME SHOWS IN THIRD PERSON IN PLAY GOES FIRST PERSON" SH2-008: **OVERTAKEN** by L125/L126 [read].
- L200 `[VR USER]` "IN AND OUT OF CUTSCENES WITH THE WARP ON" SH2-009: **OVERTAKEN** by L126 item 3 (the cutscene's end on b078, without the warp) [read].
- L201 `[VR USER]` "THE FOG LOOKS DARK AND 'MISSING A COMPONENT'" SH2-011: **ANSWERED** for the fog's look ("the fog looks really good", board L131); the far pop-in is L99 now [read].
- L202 `[FLAT]` "WARP OFF: THE RIGHT EYE LOSES ITS LIGHTING BELOW A HORIZONTAL LINE" SH2-009: **STILL OPEN**: he has played without the warp since 2026-12-04 and no note says he saw it again or that it is gone [read]; likely cured with the right-eye fix of b059 [inferred]: one question to Tefa closes it.
- L203 `[VR USER]` "THE ARMS DRAWN PITCH BLACK WITH A WHITE PATCH AT THE CUFF" SH2-012: **OVERTAKEN** by L157 (the dark hand, newer sighting) [read]. Parked.
- L204 `[FLAT]` "HELD KEYS GET THEIR TAGS DANGLING" SH2-027: **STILL OPEN** [read].
- L207 `[VR USER]` "A SHORTER DRAW DISTANCE WITH NO POP-IN" SH2-011: **STALE FACT**: he asked for the opposite on 2026-12-11: "draw distance needs to be higher", then "draw distance better thanks" (note 2026-12-11 §6) [read].
- L208 `[VR USER]` "THE TORCH'S SHADOW JUMPS SIDES BETWEEN THE EYES" SH2-014: **STALE FACT**: the flashlight has cast no shadows since b052; the same symptom today is fault F-344 (L104) [read].
- L209 `[VR USER]` "THE LAST MILLISECOND TO 72 IN THE ARMORY" SH2-015: **STALE FACT**: both candidates assume ray tracing on; it is off for good (2026-11-22) [read].
- L210 `[VR USER]` "THE OUTLINE AROUND HANDS AND GUN WITH THE WARP" SH2-013: **OVERTAKEN** by L142 / L160 [read]. Parked.
- L211 `[VR USER]` "4.2 ms TO FIND WITH THE WARP ON" SH2-015: **STALE FACT** (ray tracing on, warp on: neither holds now) [read].
- L212 `[VR USER]` "NEXT HEADSET RUN, TEN MINUTES, THE SESSION DRIVES" SH2-018: **ANSWERED** / done: the warp came up on the real headset on 2026-11-13 (the ticked row at board L291) and the ghost switches were run on 2026-12-04 (note 2026-12-04f) [read].
- L213 `[VR USER]` "THE A BUTTON DOES NOTHING AT THE MAIN MENU" SH2-016: **STILL OPEN** (no word of his found; he has started the game from the headset many times since: one question closes it) [read; inferred].
- L214 `[VR USER]` "THE DLSS GHOST IN THE RIGHT EYE: THE FIVE-MINUTE TEST" SH2-017: **ANSWERED**: the test was run on 2026-12-04, his word after each switch: full inner size "gone", ghosting fix off "same", stereo fix on "yes gone" (note 2026-12-04f). Then disproved as DLSS (note 2026-12-05d). L97 carries it [read].
- L215 `[FLAT]` "After a cutscene the simulator's right eye sometimes shows one-frame wrong pictures" SH2-009: **STILL OPEN** [read].
- L216 `[VR USER]` "WEAR THE OPENING CUTSCENE" SH2-009: **ANSWERED** in part: the screen's distance: "at least a meter further" (2026-11-13, board L295). No word found on the last ten seconds [read].
- L217 `[FLAT]` "Other cutscenes with the real camera (b008)" SH2-009: **STILL OPEN** [read].
- L218 `[FLAT]` "Mirrors in VR PLAY are still wrong" SH2-010: **STILL OPEN** [read].
- L219 `[VR USER]` "THE WARP ON THE REAL HEADSET, THE SUPPORTED WAY (test D)" SH2-018: **ANSWERED** / done, as L212 [read].
- L220 `[VR USER]` "A SEE-THROUGH SECOND PICTURE OVER THE VIEW, FIRST WEAR WITH DLSS ON" SH2-017: **OVERTAKEN** by L97 (the same double picture, five weeks on) [read].
- L221 `[VR USER]` "WEAR THIS FIRST: THE ALTERNATE-EYE WARP (AFW) IS SWITCHED ON" SH2-018: **ANSWERED**: worn many times; b032: "it felt pretty damn good honestly!" (board L187) [read].
- L222 `[VR USER]` "Tefa's eye on two small ones" SH2-015: **STALE FACT**: probes at 32 are in the build (board L174: "probes 32 still in tuning.cpp") and the fog grid was judged on 2026-12-05 [read].
- L223 `[VR CLAUDE]` "The eye-corner pieces (b005, dev tool cornermask)" SH2-015: **STILL OPEN** (held; needs the Quest connected) [read]. Worth a few per cent at most by its own numbers.
- L224 `[VR USER]` "THE HEADSET'S 30 FPS: THE GAME'S UPSCALER HAD BEEN RESET" SH2-015: **OVERTAKEN** (DLSS has been on and worn since 2026-11-12) [read].

### October to 2026-11-07

- L225-L230 `[VR USER]` "TEFA'S WEAR 2026-11-07 00:2x" SH2-029/014/006/002/021: **OVERTAKEN**, item by item: (1) shadow riding the hands: L104 (F-344); (2) the shotgun rack by hand: SH2-006, still not built as asked; (3) the shotgun jitter two-handed: L182; (4) the shotgun came back out of the shoulder holster: no newer row, **STILL OPEN** under SH2-021; (5) noted only. The 2026-11-19 board check already asked for this split [read].
- L231 `[VR USER]` "RESUME HERE: THE DRAWN GUN" SH2-002: **OVERTAKEN** by L182; his word of 2026-11-07: "now the hand is nice and solid on the weapon as i can tell so far" (board L225) [read].
- L232 `[FLAT]` "a true catch-up (no lag at all) would need RefreshBoneTransforms" SH2-002: **STILL OPEN**, conditional, low [read].
- L233 `[FLAT]` "the open fingers on the long gun's front" SH2-004: **STILL OPEN** for what it lists as left (the game's own fingers by F2, the rifle) [read].
- L234 `[VR USER]` "0.1.2 PACKED 2026-11-11" SH2-026: **STALE FACT**: the package is 76 builds old (b011 against b087); a real-headset start of a package needs a fresh pack first [read; inferred].
- L235 `[VR USER]` "two-handing costs ~15 ms a frame in the game" SH2-002: **STILL OPEN**, but measured on 2026-11-06, the day after the connector's 7 ms wait was found: measure again before believing it [read; inferred].
- L236 `[VR USER]` "THE OPTIMISER: THE CAUSE FOUND" SH2-015: **OVERTAKEN** (72 reached on later builds; the connector's cost is nothing now, board L211) [read].
- L237 `[VR USER]` "the 10-31 halving to ~30 fps in the headset" SH2-015: **STALE FACT**: done on 2026-11-06 (board L308: 21 Sacraments on and off in the headset, no change) and closed once already (board L311) [read].
- L238 `[VR USER]` "THE LEFT HAND ON THE GAME'S OWN GRIP SPOT + LOOSER ARMS" SH2-002 SH2-025: **ANSWERED** for the grip ("nice and solid on the weapon", board L225). The looser arms have no word of his: keep one elbow row (see L253) [read].
- L239 `[FLAT]` "the game's own left FINGERS on the long guns" SH2-004: **OVERTAKEN** by L233 (same capture, newer state) [read].
- L240 `[VR USER]` "SILENT HILL 2 VR 0.1.0, THE FIRST ONE-PACKAGE BUILD: WEAR IT" SH2-026: **OVERTAKEN** by L234, which says 0.1.0 gives a black headset and must not be handed out [read].
- L241 `[FLAT]` "THE GAME'S OWN FINGER MOVEMENTS, LIKE VILLAGE / RE2 / RE3" SH2-024: **STILL OPEN** [read].
- L242 `[VR USER]` "THE RIFLE LOCKED IN THE LEFT HAND (LT), ITS BOLT" SH2-020: **STILL OPEN** (never worn; and its own question, follow Village b027 or not, is unanswered) [read].
- L243 `[VR USER]` "RESUME HERE: THE FOURTH WEAR (2026-10-31)" SH2-023 SH2-006: **STILL OPEN**: the newest row of the hand reload; its fixes were never worn as far as the notes say [read].
- L244 `[VR USER]` "THE THIRD WEAR'S FAULTS, FIXED" SH2-023 SH2-006: **OVERTAKEN** by L243 (the row says "WORN, see the row above") [read].
- L245 `[VR USER]` "THIRD WEAR 14:46" SH2-023: **OVERTAKEN** by L244 / L243 (the row says so) [read].
- L246 `[VR USER]` "SECOND WEAR 14:35 READ; FIXES BUILT, NOT INSTALLED" SH2-023: **OVERTAKEN** by L245 [read].
- L247 `[VR USER]` "TWO HANDS ON THE MAP AND THE LONG GUNS, PROVED ON THE SIMULATOR" SH2-002: **STALE FACT**: the map left the right hip (left back since b027) and the two-hand hold was worn the same day (L245, L246) [read].
- L248 `[VR USER]` "2026-10-31 CHANGES, INSTALLED, NOT WORN" SH2-005: **STALE FACT**: every spot in it has moved since (note 2026-12-04b has today's table) [read].
- L249 `[VR USER]` "THE LEFT GRIP'S ITEMS, INSTALLED, NOT WORN" SH2-005: **STALE FACT**, as L248 (the row carries its own correction) [read].
- L250 `[VR USER]` "THE WEAPONS ON THE BODY, INSTALLED, NOT WORN" SH2-021: **STALE FACT**: worn (he holstered the shotgun on 2026-11-07, board L229) and the melee spot moved to the right back on 2026-12-04. Left under SH2-021: L225 item 4 [read].
- L251 `[VR USER]` "ONE BUTTON LAYER, INSTALLED, NOT WORN" SH2-022: **STALE FACT**: worn 2026-10-31 and closed on 2026-11-11 (board L313); the layer's newest test is L146 [read].
- L252 `[VR USER]` "hand reload distances and fit: worn once" SH2-023: **OVERTAKEN** by L243 [read].
- L253-L254 `[VR USER]` "Elbows feel stiff with the C++ arms" SH2-025: **OVERTAKEN** by L238 (looser arms built 2026-11-05); the newest elbow idea is L118 (SH2-063) [read].
- L255-L261 `[VR USER]` "WEAR THE PISTOL RELOAD BY HAND" SH2-023: **ANSWERED**: worn 2026-10-25 and four times on 2026-10-31 (board L91); reloads "improving a lot" (board L243) [read].
- L262-L265 `[VR USER]` "FINGER POSES: WEAR THEM" SH2-024: **STILL OPEN** on paper (no word of his on the fingers found); the poses have been in every wear since October, so one question closes it [read; inferred].
- L270-L273 `[FLAT]` "Window: found fullscreen 1920x1080 AGAIN" (no ID): **STILL OPEN**: the board's own correction (L91) says the game rewrites the window each time; nothing says it now holds [read].
- L274 `[VR USER]` "SHADOWS: THE CAUSE FOUND AND BOTH FIXES BUILT, INSTALLED, UNWORN" SH2-014: **ANSWERED**: "head shadow works, so does gun shadow" (2026-11-07, board L225) [read].
- L275-L276 `[FLAT]` "Same armory spot, flat, with no UEVR" (no ID): **STALE FACT**: the "20 ms processor floor" was our connector's 7 ms wait (board L236, 2026-11-05) and the armory's limit is now measured thread by thread (notes 2026-12-10c to 2026-12-11) [read].

## 2. `[PD]` rows

- L101 "POWER LINES IN THE PUDDLE REFLECTIONS" SH2-065: **STILL WORK**, but half is done: note 2026-12-06 already measured it at 2 spots: no setting puts a wire in a puddle (the reflected scene is a coarse block copy). What is left is only "a small pass of ours"; say so in the row [read].
- L102 "A SHARPER FALLBACK FOR THE PUDDLES" SH2-035: **STILL WORK**, partly done: note 2026-12-06 has the pictures (`SmoothBias 0.5`: clear shapes, the road looks wetter); owed: its cost and his eyes in the headset [read].
- L103 F-350 the pad box, SH2-062: **STILL WORK** (FAULTS.md: open) [read].
- L104 F-344 shadow on a different side for each eye, SH2-060: **STILL WORK** [read].
- L105 F-329 right eye wrong while flat, SH2-059: **DUPLICATE** of the ticked row at board L299 ("NOT SEEN AGAIN in three full opening cutscenes", 2026-11-12) and of L215 for what is left [read].
- L106 F-328 the simulator crashes on every close, SH2-058: **STILL WORK**, but not ours (the fault is inside the simulator's own file); belongs under "not ours, watched" in FAULTS.md [read].
- L107 F-304 `cvar_ab.py` deletes the settings file, SH2-057: **STILL WORK** [read; the tool was not opened].
- L108 F-303 the roughness value does not take, SH2-056: **STILL WORK**, low: its value belongs to ray-traced reflections, which are off for good [read; inferred].
- L109 F-301 a short freeze every 4-5 s, SH2-055: **DONE**: closed on Tefa's word of 2026-11-16, "GONE" (board L288, SH2-031). Mark F-301 fixed [read].
- L110 F-300 a crash on quit, SH2-054: **STILL WORK**, low [read].
- L111 F-296 12 hand poses name shapes never defined, SH2-053: **STILL WORK** (the shotgun's is cured in b025; the rest open) [read].
- L112 F-295 the Continue save kills James, SH2-052: **DONE**: runs start from named saves (`saveswap.py`, notes 2026-12-10d and 2026-12-10e §1, SH2-050) [read].
- L113 F-068 build numbers ran four behind, SH2-051: **DONE** in effect: the history and the notes agree from b023 on (its own text); nothing left to do but the habit [read].
- L118 "JAMES'S ARMS STRETCH" SH2-063: **STILL WORK** [read].
- L119 "A NEWER MAINLINE UEVR" SH2-061: **STILL WORK**; its first step (what changed) was answered by the research lane on 2026-12-12: `engine-research/inbox/2026-12-12-gr-newer-uevr-gamma-hook.md`, not yet cited anywhere [read].
- L120 "THE WARP FOR THE STILL WORLD ONLY IS OURS" SH2-001: **STILL WORK**, parked by Tefa ("save the idea for another time please") [read].
- L139 "THE RED EDGE: Tefa's two game options" SH2-036: **DUPLICATE** of L151 (a fact for that row, not work) [read].
- L151 "THE RED DAMAGE EDGE IS ON SCREEN IN VR" SH2-036: **STILL WORK**; its "ask him for its name first" is answered (L139) [read].
- L152 "THE PUDDLE'S SHARP REFLECTION GOES WHEN THE HEAD TILTS DOWN" SH2-035: **DONE**: "his call, not asked yet" was asked and built (L132); the rest is L102 [read].
- L156 "THE FRAME WARP IS PARKED, NOT REMOVED" SH2-001: a standing fact, keep as the ONE header of a parked group; its last sentence (the idea for PureDark) is replaced by L120 [read].
- L158 "THE TWO EYES' VELOCITY PICTURES ARE ONE PICTURE" SH2-001: **STILL WORK**, parked [read].
- L185 "WHAT THE BOARD CHECK FOUND (2026-11-19)" (no ID): **DONE** except its item 3 (split the 2026-11-07 wear, see L225) [read].
- L198 "ONE CONTROL LAYOUT FOR EVERY VISCERAL MOD" SH2-022: **STILL WORK**, but the work left is Tefa's ("the shared table itself"): the gate should be `[USER]`, and the SH2 half is in note 2026-12-04b [read].
- L205 "PERMISSION FROM PUREDARK TO REVERSE ENGINEER HIS FRAME WARP" SH2-001: not work: a standing fact; move to the lines above the OPEN block [read].
- L206 `⏸` "IF PUREDARK SAYS NO: OUR OWN FRAME WARP" (no tag): history, answered by L205; move out [read].
- L266-L269 "Take the probe keys out of fire.cpp" (no ID): **STILL WORK**: the keys are still in `dev-archive/native/src/fire.cpp` (F7, F8, F9, F11) and there is no `lock.cpp`; its condition is met (the lowered trigger was worn 2026-10-25) [read].

Also inside the block, not tagged: the `✅` rows L121, L123, L124, L131, L155 (done: move under a "Done" heading) and the 5,800-character `📜` history row L140 (move below the block).

## 3. Rows with no ID

- L122 James killed in slot 0: **SH2-050** (named saves), or no row at all (section 1).
- L162 the hurt red edge: **SH2-036**.
- L166 double doors: **needs a new ID** (the row says so itself).
- L178 xr-tape's first run: **needs a new ID**.
- L181 the start crash count: **SH2-032**.
- L184 left for the simulator: split: (1) **SH2-019**, (2) **SH2-032**, (3) **SH2-002**, (4) **SH2-020**, (5) done under **SH2-050**.
- L185 the 2026-11-19 board check: none needed (a board chore); its item 3 is **SH2-029**.
- L206 our own warp if PureDark says no: **SH2-013** (the feature list names it there).
- L266 the probe keys, the lock, the pump: **SH2-030** for the probe keys, **SH2-006** for the pump and the lock.
- L270 the window going fullscreen: **needs a new ID**.
- L275 the armory flat with no UEVR: **SH2-015**, or no row (section 1).
- Wrong ID rather than none: L135 (SH2-042, should be SH2-035) and L137 (SH2-036, the lens vignette: **needs a new ID**).
- The feature list itself is behind the board [read in `feature-ids.md`]: SH2-045 is still named "per-eye DLSS without the stereo fix" (the board uses it for the double picture); SH2-042 says "on the menu layer" (disproved twice); SH2-064 is named for the draw distance (the board uses it for the pop-in); SH2-044's name is a pasted row title; SH2-033 and SH2-029 are umbrellas still "to be split".

## 4. The 11 inbox notes

- `2026-11-12-mod-dlss-cutscene-crash-reading.md`: **taken**: ENGINE-DOSSIER section 13 cites it by name [read].
- `2026-11-12-mod-uevr-2d-mode-source-reading.md`: **taken**: the dossier (section 12 area) and note 2026-11-12c cite it [read].
- `2026-11-22-mod-window-view-layer-reading.md`: **taken**: note 2026-11-22-start-crash-is-not-window-view ("the reader, three passes; inbox files of 2026-11-22") and dossier section 18 hold its swapchain finding [read].
- `2026-11-22-mod-start-crash-without-window-view.md`: **taken in summary**: the same note and dossier section 18 ("the start crash: UEVR's Ghosting Fix keeps a scene state the game frees"). Its addresses (the function at image + 0x380a020) are in neither [read].
- `2026-11-22-mod-uevr-scene-state-race.md`: **taken in summary**, same two places [read].
- `2026-11-25-gd-crashes-21-to-22-november.md`: **still unread material** [inferred]: no note or dossier line cites it; the two crashes it lists do appear in note 2026-11-22b from the live side, but its proposal (sort the nine crash dumps by where they died) is on no row.
- `2026-12-09-reader-traversal-spots.md`: **partly taken**: note 2026-12-10 uses its class names and points at it for the memory spots ("the reader's note in inbox/"); not in the dossier. Still the only source for the memory-spot classes that L126 needs [read].
- `2026-12-10-reader-lamp-shadows.md`: **taken**: note 2026-12-10e section 3 [read].
- `2026-12-10-reader-lamp-shadows-2.md`: **taken**: the same section (the per-lamp switch it found) [read].
- `2026-12-10-reader-queue-submit-callers.md`: **taken**: note 2026-12-10h cites it and carries its table [read].
- `2026-12-10-reader-rhi-functions.md`: **partly taken**: the inline-replay function and the 2.1 ms hand-over are in notes 2026-12-10f/h; its section 3 (what decides parallel translation) and section 4 (the decal passes) are in no note, and the parked decal work (L115) will want them [read].
- Beside the 11: `engine-research/inbox/` holds two research-lane notes of 2026-12-12 (the newer UEVR, the render graph's worker way) that nothing cites yet; they belong to L119 and L115 [read].

## 5. Facts above the OPEN block that are no longer true

- L25: "Installed ... now (2026-11-19): ... build b032". Installed today: **b087** (2026-12-11). L91 says b033 and L93 says "installed now: b063": all three are old [read].
- L91: "the frame warp is switched on by the plugin after the start". The warp has been parked since b052 (2026-12-04): off unless `sh2vr_warp.txt` is in the profile [read].
- L91: "Performance: 72 a second with the warp on b032". Without the warp now; his last word: Medium "works great, just needs that little more push to be a consistent 72fps" (2026-12-11) [read].
- L93: the shared blocking map "switched OFF, unrun". On by default since b064 and proven on the pretend headset; worn on 2026-12-17 (off against on "looks the same") [read].
- L31-L32: "already windowed 1920×1080 ... Not yet 1280×720". Set to 1280x720 several times; the game rewrites it (L91 already says so; the old lines still stand above it) [read].
- L33-L36: "Driving it": the Steam link plus the injector by hand. The mod's own launcher does it since 2026-11-05, and runs start from named saves since 2026-12-10 [read].
- L39-L44: the "Performance baseline" (40 fps, a 20 ms processor floor) is October's; the floor was our connector's wait (2026-11-05) [read].
- L11-L12: "Tested with PureDark's AFW build ... in the game folder as `UEVR AFW b6\`": it ships inside our package since 2026-11-05, and with the warp parked row L119 asks whether the fork is still needed [read].
- Not in the top lines at all, and standing rules today [read in the next-session prompt]: ray tracing off for good, the stereo fix OFF, the Ghosting Fix OFF from every start, the bounce light on everywhere, the corner shading ON, DLSS Balanced the floor. One short "the rules today" line above the block would save every session the search.
- Fine as they are: the old PC names, the `LIVE:` line, the OPEN heading's own text.

## A suggested shape after the tidy [inferred]

About 45 rows: the 15 top rows that are live (L97-L104, L115-L120, L126); one row each for the features still waiting
for his eyes (SH2-043 grabs, SH2-034 sleeve, SH2-040 health items, SH2-038 + SH2-041 flashlight and counter, SH2-035
eyes after a load, SH2-046 + SH2-010 mirrors, SH2-037 X in a cutscene, the lens vignette); ONE parked group under L156
for the 17 warp rows (8 still open, 9 overtaken or answered); one start-crash row (L173 + L181); the old-gun rows cut to four (SH2-002 long gun, SH2-006 pump
and rack, SH2-020 rifle, SH2-023 reload); and five one-line questions for Tefa that each close a row: the A button at
the main menu (L213), the right eye losing its lighting with the warp off (L202), the finger poses (L262), James
moving off (L183), the shotgun coming back out of the shoulder holster (L225 item 4).
