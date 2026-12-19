# 2026-12-20: Tefa's b123 clips read frame by frame; the end dip, the start pulled back, the dim box, the shadow, the shimmer; b124 built, not installed

[ID SH2-081], [ID SH2-078], [ID SH2-082], [ID SH2-083], [ID SH2-084], [ID SH2-064]. After note 2026-12-19l. Tefa wore b123
(with `sh2vr_cutlastframe.txt`) on the real headset 23:55 to 00:12 and sent 11 clips (CapCut exports, 2880 x 1440, 60 a
second; they stay on the Build PC: `D:\Capcut export\`). Read here by per-frame brightness, every-frame contact sheets
and flicker maps (frame-to-frame change). Nothing was launched (another session tested RE8). His run log:
the profile's `log.txt` of 2026-12-19 23:55 to 2026-12-20 00:12.

## 1. The cutscene's end: the black is lifted by the game, then our fade-in dips it again `[measured, clip + log, n=1]`

Tefa: *"after the cutscene ends, there is like a very tiny quick fade to black after the camera is already in my control"*.
Clip "cutscene end 1", brightness per frame: frames 0-41 the fade to black (our "1.50 s left: black now"); **frame 42-43
two frames of the cutscene's flat last shot; 44-128 (1.45 s) the play view at full brightness, James's subtitle on; frame
129 down to 6 from 31 in one frame, then up over 0.35 s.** The log: BLACK NOW at the finish, the flat screen off, then
"the switch is done, fading back in after 1.53 s". So the hold's black did not hold: **the game lifts the camera's
black itself when its cutscene finishes** `[inferred from the timing]`, and our fade-in from black 1.5 s later is the dip.

b124: the black of a hold (and of a start) is set again every frame until our own fade-in; and after the game's own
stop / finish / skip handler, black again in the same frame (`on_event_post`).

## 2. The cutscene's start: the view pulled back, James's arms floating `[measured, clip, n=1]`

Tefa: *"when the cutscene starts, camera is pulled back and when looking down far enough, James hands are still
visible"*. Clip "cutscene start 1" (an armchair pickup): frames 0-32 play, the hands over the chair; **frame 34 the view
jumps back, 36 further back with James's arms small in front; from 38 the hands gone (the paused-world state), the
fade.** Why `[inferred-static]`: the pack puts the eye at James's BODY every frame (`libs/input.lua`,
`on_early_calculate_stereo_view_offset`, `getVRCameraOffsets`), while the game's own camera stands about 1.45 m behind
him (the place lines: camera x = James x - 145). b122/b123 pinned the GAME's camera, so the eye went 1.45 m back,
plus wherever the cutscene put James. The pretend-headset run of 2026-12-19l could not show this: its proof measured
the camera manager (0 cm), not the eye.

b124: `cutscreen::on_pre_view` (called from the plugin's `on_pre_calculate_stereo_view_offset`, after the pack's early
callback): outside a freeze it keeps the eye's base place and turn each view; during a freeze it writes them back, so
the frozen world is seen from exactly where the player was; the head still turns on top. The PROOF line now also says
how far the eye would have jumped without the hold. And `sh2vr_freeze` to the pack (bridge + main.lua): the freeze
counts as a cutscene from its first frame, so the VR hands and arms go at once.

## 3. The dim box coming out of a cutscene [ID SH2-083] `[seen, clip, n=1]`

Tefa: *"the main menu dim background, that has to go, as coming out of a cutscene, that produces a main menu sized dim
box in front of me"*. Clip "end of cutscene 2": during the fade-in a dark rectangle covers most of the view, its lower
edge visible near the bottom. Not found yet which widget it is: needs the game running (the UI layer's widgets during
a cutscene's end, the main menu's background widget).

## 4. James's shadow: only the arms [ID SH2-084] `[seen, clip, n=1]`

Tefa: *"in the first room with the first enemy, only James hands appear on the shadow that the light coming from window
behind him casts"*. Clip "James shadow": the floor shadow is two arm shapes, no body, no head. The body and head are
hidden for the first-person view (`HideBoneByName` on the neck and the pack's arms-only mesh) and hidden parts cast
no shadow `[inferred]`. Way to try: the hidden mesh with "cast hidden shadow" on, or a shadow-only copy of the body.

## 5. The shimmer [ID SH2-082] `[measured, clips]`

The six clips (a dark room's window, graffiti walls, a brick alley, a diner, a garage). Whole-picture brightness steady
(no pulsing light). Clip "shimmer 1", head still (frames 70-200): **the flicker sits almost all in the window's fine
wire mesh against the bright outside; the thin wires crawl from frame to frame** while the walls hold. That is fine
detail breaking up because the game draws each eye at about 58 % (DLSS Balanced) and scales up. The brick alley clip
shows no hot spot beyond edges moving with the head (the video export softens fine sparkle). Ways to try, worn: DLSS's
newer model (a preset) if the game's DLSS allows it, the game's sharpening off, Quality instead of Balanced (Tefa's
floor is Balanced, so this is allowed, at a cost).

## 6. The huge lag [ID SH2-064] `[measured, clip]`

Clip "huge lag": one jump of about 40 degrees of turn between two frames (37 to 38), smaller jumps at 6, 8 and 16: the
picture stood still and then caught up. The loading-hitch family (SH2-064 / SH2-015); its time was not given, so
the log line was not matched.

## 7. Built, not installed

b124 = b123 + sections 1 and 2 (`cutscreen.cpp`, `cutscreen.h`, `plugin.cpp`; `sh2vr_bridge.lua`, `main.lua` in the repo's
mod folder), compile-checked. **Not installed**: the game's folder still holds b123 and the installed scripts are the
old ones. `cutscreen.cpp` is at 794 lines: split before anything more goes in.

## 8. Next

/lm on the pretend headset first (nobody needed): install b124 (plugin + the two scripts), the town-start street
cutscene: the PROOF line's "the eye would have jumped N cm" (expect about 145 + the cutscene's move), simulator pictures
before and during the freeze (the same view?), the hands gone from the first frozen frame, and at the end no picture
between the black and the fade-in (brightness of simulator pictures every 0.4 s through the end). Then Tefa wears it.
