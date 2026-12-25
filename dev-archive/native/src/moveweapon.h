// moveweapon.h -- THE WEAPON STAYS IN JAMES'S HAND THROUGH EVERY MOVE ([ID SH2-097], 2026-12-25, b197).
// Tefa 2026-12-21, worn b137: "for vaults and crawls and squeezes, can we try to make the weapons visible in every tipe of
// move when James is holding one, right now the weapon dissapears from hand while in move".
//
// Why it went away `[inferred-static 2026-12-25]`: ours. The weapon's visible part hangs on our VR arms; in a move the arms are
// hidden with all that hangs on them (ik.cpp), and James's own body is shown instead, with an empty hand. The weapon's ACTOR
// still sits at his own hand (hand_r_socket), so its visible part only has to go home for the move.
//
// Who moves it: the pack, not us. Its attachments library keeps the book of what hangs where, looks every 200 ms and would
// take the weapon back; it already sends it home in a vault or climb (a cutscene to it), unseen. So the plugin says "sh2vr_move"
// 1 / 0 (sh2vr_bridge.lua), main.lua lets the weapon go home at once and gives it back at the end, and here only its visible
// switch is kept right: with James's body, hidden from the end of the move until it is back on the VR arms.
// twohand.cpp lets a long gun go for the move and takes it again after it while the left grip is still held.
// Off: sh2vr_nomoveweapon.txt in the profile (looked for at every move's start) = the b196 way.
#pragma once

namespace sh2vr::moveweapon {

void tick(float delta);   // once a frame, right after traversalview (it knows the move) and before ik (it hides the arms)
bool away();              // the weapon is, or is about to be, in James's own hand: nobody of ours may place it now

bool busy();              // a move plays, or the weapon is not back on the VR arms yet: its visible switch is this file's

} // namespace sh2vr::moveweapon
