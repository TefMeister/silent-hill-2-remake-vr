// meleesound.h -- THE MELEE SWING'S "WHOOSH" MUTED, THE HITS KEPT (row SH2-040; Tefa 2026-12-04, worn: mute only the
// melee swing's whoosh, "very annoying as it plays on many occasions"; the hits on enemies and walls stay).
//
// Built 2026-12-05 with no game running (/pd). Read from the exe [inferred-static 2026-12-05]: the game's sounds in its
// animations are its own notify `AnimNotify_SHAkEvent` (fields AudioEvent, EventReference, AttachName, bFollow ...) with
// a callable function `ProcessNotify`. A hook on that function reads the notify's AudioEvent and refuses it when its name
// has one of the swing words (settings.h MELEE_WHOOSH_WORDS) while James is in a melee attack (combat input mode 10 or
// 11, or within MELEE_WHOOSH_AFTER_S of one): enemy swings and every hit sound pass. [hypothesis] until run: whether the
// game calls ProcessNotify through the engine's function call (then the hook sees it) or straight from its C++ (then it
// does not: the log's report line says how many calls the hook saw), and what the whoosh's event is called. The
// recorder logs every sound event played during James's melee attacks, so the first run names it either way.
#pragma once

namespace sh2vr::meleesound {

void tick(float delta);

} // namespace sh2vr::meleesound
