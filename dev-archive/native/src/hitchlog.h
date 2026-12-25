// hitchlog.h -- WHAT THE LONG FRAMES ARE MADE OF (b196, 2026-12-25; SH2-064 / SH2-015, dev only: no file, nothing).
// Known: walking on NEW ground 3.4 % of the frames miss their time, on ground already seen 0.8 % (note 2026-12-17b); Tefa: "the whole
// game just like stutters for just a little tiny bit". Not known: what is made for the first time in those frames. This writes it down:
// for every shown frame the time since the last one, the graphics programs made in it, the pictures and buffers made, the blocks of card
// memory taken (each with the time spent inside those calls, whatever thread), and the parts of the world that came or went.
// A long frame gets one line, with where James was and how fast he went; every 30 s a summary compares the long frames with the
// ordinary ones, because a thing that is made in every frame explains nothing.
// The idea (a ledger of what each slow frame did) is from LTSharpe's OblivionRemasteredPerformanceFix (its HitchLedger); the code is ours.
//
// It only counts and times calls the game makes anyway (its graphics device's function table points at ours, which call the real ones).
// NOT seen by it: programs taken ready-made from a pipeline library, the engine's own rubbish collection, waiting for the card.
// sh2vr_hitchlog.txt in the profile = on (looked for every 2 s); a number in it = the long frame in ms (else 20).
#pragma once

namespace sh2vr::hitchlog {

void on_present();        // the presenting thread
void tick(float delta);   // game thread: where James is, the parts of the world

} // namespace sh2vr::hitchlog
