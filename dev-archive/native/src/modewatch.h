// modewatch.h -- WHO TAKES THE GAME MODE AWAY (2026-12-31, SH2-145 / F-668): a watch, and a refusal on the two routes that are ours to refuse.
//
// What is known (notes 2026-12-29, 2026-12-30): at the first clean-up of unused objects after James is in play the world's game mode
// field is empty, and the game falls where it asks the game mode for something. A clean-up empties that field only for an object that
// was REMOVED before (marked for removal); so somebody removes the game mode, up to a minute earlier. Not known: who.
// A suspect in our own house, read 2026-12-31: several of our modules remove "their" actor by a bare address after asking only whether
// SOMETHING lives at it (ue::alive: "ANY object at that address"). After a load the old actor is gone and its address can belong to
// another object. hands.cpp and ik.cpp have done this since 2026-10-23, the pack's controllers.lua does the same; the crash is known since 2026-12-19.
// Not proven: the watch is here to say.
//
// Three things:
//   1. ue::destroy_actor (ue.h): every removal of an actor by our own code goes through it. A game mode, a game state or a player
//      controller is REFUSED and said; every other removal is remembered (who, what) for the lines below.
//   2. A hook on the game's scripted "remove this actor" (Actor.K2_DestroyActor): the route of the pack's Lua and of every blueprint.
//      A game mode coming through it is REFUSED and said, with the thread and where the call came from (module + offset, 12 steps).
//   3. Every frame the world's game mode is looked at: a new one is named; the moment it is marked for removal, or the field is empty,
//      is said with the frame's count of removals and the last one of ours. A removal by the game's own compiled code passes 1 and 2
//      unseen: then line 3 comes alone, and that itself is the answer ("not ours, not a script").
//
// sh2vr_nomodewatch.txt in the profile = not installed at the next start.
#pragma once

#include "ue.h"

namespace sh2vr::modewatch {

void tick(float delta);                                   // game thread
bool may_remove(API::UObject* actor, const char* who);    // ue::destroy_actor asks; false = refused (and said)

} // namespace sh2vr::modewatch
