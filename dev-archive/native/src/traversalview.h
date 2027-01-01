// traversalview.h -- JAMES'S BODY IS NOT DRAWN TO THE EYES WHILE HE VAULTS, SQUEEZES OR CRAWLS ([ID SH2-008], b070).
// Seen 2026-12-09 on the pretend headset, Tefa's own vault: firstperson.cpp kept the view at James's place, and half a
// second in the view was INSIDE HIS JACKET: the move's animation leans the body through the spot the head camera
// glides along. Tefa, asked the same evening (three choices): "Smooth glide, body hidden".
//
// What it does: while the pawn's traversal part says a move is playing (`Traversal.CurrentlyPlayingTraversal` set:
// crawl 1, squeeze 2, vault 3, climb 4), the body mesh is taken out of the picture's main pass and depth pass. It
// goes on animating and moving James (it is not hidden, so nothing that follows its pose stops), and the shadow-only
// copy of shadows.cpp goes on casting his shadow. The arms are our own mesh on the controllers: they stay. When the
// move is over (TRAVERSAL_VIEW_END_S without one) the body is drawn again. Each change is read back and logged.
// Off with firstperson's switch file (sh2vr_gamecam.txt) or settings TRAVERSAL_VIEW_HIDE_BODY.
#pragma once

namespace sh2vr::traversalview {

void tick(float delta);
bool arms_hidden();    // the VR arms are to be hidden now (a move is playing and the file says so); ik.cpp asks every tick
bool in_traversal();   // a vault, squeeze, crawl or climb is playing now
bool own_body();       // ... and James's own body and arms are shown for it (moveweapon.cpp)
bool riding_death();   // b226 [ID SH2-205]: James is dying and the view rides his head already (deathview.cpp)
bool body_drawn();     // his body is not hidden by us now

bool near_move();   // 2027-01-01 (SH2-231): a vault, squeeze, crawl or climb plays, or ended less than VIEWEASE_AFTER_S ago (never a death)

} // namespace sh2vr::traversalview
