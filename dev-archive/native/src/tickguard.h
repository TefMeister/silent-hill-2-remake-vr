// tickguard.h -- THE GUARD ONE LEVEL HIGHER (2026-12-31, SH2-145 / F-668): NO GAME MODE = JAMES'S PARTS ARE NOT TICKED THAT FRAME.
//
// Why: three crash places so far, all the same event: at the engine's clean-up the world loses its game mode, and the game asks the game
// mode for things without testing the answer. volumeguard.h and modeguard.h each stand at one such question; on 2026-12-30 the game fell
// at a third (exe + 0x2A7EF85, James's rain part, through exe + 0x29E0FD0), and that question has too many users to stand at each.
// Read from the exe 2026-12-31 (note of that day): all three places are reached from two tick routines:
//     exe + 0x2AB63B0   James's own tick: the engine's tick for him, then fifteen of his parts, one after the other (one function table)
//     exe + 0x2AFCD80   the tick of a part that ticks its own list of sub-parts (eleven function tables: the combat part and its kin)
//
// What: those twelve table entries are pointed at stand-ins. Each asks the object for its world (the game's own question) and reads that
// world's game mode: there = the game's tick, untouched. None = the tick is left out for this frame and counted.
// Which step runs last: the game's tick, whenever there is a game mode. Without one nothing of it runs: James stands still, the game
// does not fall, the log says so and the player can load a save. It does not bring the game mode back: modewatch.h looks for who takes it.
//
// Written over only when every entry holds the routine this was found with; sh2vr_notickguard.txt in the profile = not installed.
#pragma once

namespace sh2vr::tickguard {

void tick(float delta);   // game thread, before the engine's tick

} // namespace sh2vr::tickguard
