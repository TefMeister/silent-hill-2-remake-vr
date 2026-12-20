// fadepanel.h -- no dim box coming out of a cutscene [ID SH2-083] (b125, 2026-12-20).
// Tefa: "the main menu dim background, that has to go, as coming out of a cutscene, that produces a main menu sized dim
// box in front of me". It is the game's own HUD fade panel, GameplayFade_WidgetBP_C (native SHGameplayFadeWidget, a
// child of GameplayHud_Widget_C): a full-screen dark sheet (colour 0.19 0.20 0.20, opacity 1) the game shows while it
// fades the picture in. UEVR draws every widget on its menu plane in front of the face, so in VR that sheet is a
// floating box, not a fade; our own fade is the camera's and darkens the world itself. Live, pretend headset
// (recon/2026-12-20b-b124-pretend): run1 the box at 2.1 and 2.4 s after the end's black (brightness 32.5 and 10.7 between
// black frames); run2 with the panel collapsed, black (0.3) until our fade-in and no box [measured 2026-12-20, n=1 each].
// This keeps every instance collapsed in play, as crosshair.cpp does. sh2vr_fadepanel_keep.txt in the profile folder
// leaves the game's panel alone (to compare).
#pragma once

namespace sh2vr::fadepanel {

void find(float delta);   // pre-engine tick: refreshes the list of fade panels now and then (and reads the switch file)
void hide();              // post-engine tick: collapses a panel the game made visible again
int shown_again();        // how many times the game made the panel visible again

} // namespace sh2vr::fadepanel
