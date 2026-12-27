// gputimer.h -- THE GRAPHICS CARD'S TIME, STEP BY STEP (2026-12-27, rows SH2-163 / SH2-168). A measuring tool, OFF by default:
// with no switch file not one byte of the game is touched. BUILT, NEVER RUN.
//
// Tefa, 2026-12-26: "take the game apart in ways that gives us exactly the numbers for what costs how much and what does
// what, so we have the sum of things that make up the performance we get".
// What was missing: the engine's own card timer gives ONE number a frame (dossier 45), and this shipping exe has no timer
// per drawing step (r.GPUStatsEnabled is not in it). Switching parts off one by one named the bounce light as 45 % of
// the card's frame at the car park, and then found none of that cost behind any of the bounce light's own switches
// (note 2026-12-26c section 7). To see where it sits, the steps themselves must be timed.
//
// How: the same stand-ins as cmdcount.cpp (the command lists' function table), plus Direct3D's own clock marks.
// Every command list is cut into SEGMENTS: a run of work of one kind. A new segment starts when the kind changes:
//   D  draws into one picture shape     key = the picture's width, height, left edge, colour targets, depth yes/no
//   C  compute jobs of one program      key = the program (its pipeline object); the first job's size is kept as a hint
//   I  indirect work of one program     key = the program
// At each start a clock mark (a timestamp query) is put into the list; the list's Close puts the last one. The card
// writes the time at which it REACHES each mark, so a segment's time = the next mark of the same list - its own.
// Once a frame, on the presenting thread, the marks are copied out by a list of our own (read back four frames later).
// Every GPUTIMER_REPORT_S the sums go to sh2vr_gputimer.tsv in the profile (kind, key, ms a frame, segments a frame,
// hint), biggest first, and one log line gives the total.
//
// What a key is NOT: a name. The programs have no names in this exe. Names come from comparing two tables: the game as
// it is against one part switched off (recon 2026-12-26c: the rows that vanish are that part), and from the hints
// (a compute job as wide as the eye's picture works on every pixel; one of 1/16 of it works on probes).
//
// Which step runs last: ours only reads; the marks add no work the card would not do, a few hundred small commands.
// What it cannot see: time the card spends between lists, the injector's and the headset's own lists (they have their
// own function table when they are another kind of list), anything on a copy-only queue.
//
// sh2vr_gputimer.txt in the profile = on (looked for every 2 s). Once on, the stand-ins stay until the game closes;
// with the file gone they mark nothing.
#pragma once

namespace sh2vr::gputimer {

void on_present();   // the presenting thread

} // namespace sh2vr::gputimer
