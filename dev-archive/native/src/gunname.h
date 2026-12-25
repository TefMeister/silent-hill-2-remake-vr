// gunname.h -- a name for a gun of ours (SH2-127, fault F-597, 2026-12-25).
// The game keeps every weapon's row name in the weapon itself (settings::WEAPON_ROW_NAME_AT, not a reflected field) and looks its
// tables up by it. A gun we spawn has none, and two of the game's fifteen look-ups never check for "not found":
//   exe+2A99A7B  the dodge  [verified-live 2026-12-25, n=2: with a nameless revolver the first dodge crashed the game; with the name
//                           6 of 6 dodges and 21 of 21 hits passed, all three guns, b188]
//   exe+2A92691  something with a kind of damage  [inferred-static 2026-12-25; three kinds of hit on a nameless gun did NOT reach it]
// So a gun of ours gets the name the game itself uses for the empty hand, "NoWeapon": it has a row in those tables, and unlike
// "Pistol" it can never be mixed up with the rounds, the item or the holster of a gun of the game's.
#pragma once
#include "common.h"
#include "ue.h"

namespace sh2vr::gunname {

constexpr const wchar_t* LENT = L"NoWeapon";
constexpr const char* LENT_TEXT = "NoWeapon";

bool lend(API::UObject* weapon);        // true when the game's own function then answers with it
void take_back(API::UObject* weapon);   // nameless again (the dev command `names 0`: to see the fault)

} // namespace sh2vr::gunname
