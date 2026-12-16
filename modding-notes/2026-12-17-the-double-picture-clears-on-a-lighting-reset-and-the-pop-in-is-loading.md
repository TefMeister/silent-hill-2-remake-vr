# 2026-12-17: the double picture clears on a lighting reset; the pop-in is loading, not puddles (b087, worn)

Build PC, /ms, Fable, real headset (Quest 3, Virtual Desktop), Tefa wearing, 00:43 to about 01:25. Build b087,
nothing rebuilt. The session started the game on Tefa's word (`launch.py headset`); the first start died before the
menu (the known occasional start crash), the second was clean (main menu after 152 s).

## 1. The double picture [ID SH2-045]

Showing at the main menu (the restroom) straight after the start, as always. The Ghosting Fix is off in this build,
so it is not the cause `[verified-live 2026-12-17, n=1]`.

Tefa, in order:
- "right eye holds it" (one eye closed at a time) `[reported]`.
- "when it appears, it is on everything like a layer right in front of my eyes".
- "when i turn my head it seems to turn in the opposite direction like pan out, but actually i can just look at it,
  it is still like a spacous flat screen version of the room i'm in".
- His headset screenshot (Pictures/Screenshots, VirtualDesktop.Android-20261217-005048.jpg): a dim, much LARGER copy
  of the restroom (a urinal about three times the size of the real one) over the real room, with the menu words.

What was switched live, and his word after each:
1. `sh2vr_lightshare.txt` 1 -> 0 (each eye its own blocking map; the log confirmed): "looks the same". Put back.
   `[disproved 2026-12-17, n=1]` the shared blocking map as the cause.
2. The injector's menu layer, `UI_Size` 2 -> 1 -> 2 through the connector (the log's `watch: the menu layer changed`
   line confirmed both): "no difference, only the main menu text size changed". So the second picture is NOT on the
   menu layer `[disproved 2026-12-17, n=1]`; it is inside the right eye's own game picture. (The session's first
   guess, from the "flat screen that stays put" description, was the menu layer. Wrong.)
3. `r.Lumen.ScreenProbeGather.ScreenTraces` 1 -> 0 through `sh2vr_devcvars.txt` (log: applied): **"it's gone now and
   no change to the room as far as i can tell"**.
4. The same setting 0 -> 1 again (log: applied): the second picture did NOT come back ("damn it doesn't"), and it did
   not come back in the 25 minutes of play after (town streets, the armory): "no double so far".

Reading `[hypothesis]`: the setting itself is not the cause (back on, no ghost). Changing it makes the engine throw
away the bounce light's screen history, and the second picture was a stale picture held in that history for the
right eye (a wrong-sized or pre-injection picture: larger than the room, flat, standing still in the world). This
fits the history of the row: "a state, not a setting", cleared by itself a few seconds after unrelated changes
(2026-12-05), cured by full inner size and by the native stereo fix (both change how that history is sized), there
after every start. `n=1`: one clear, not yet repeated.

NEXT (no build needed first): at a fresh start with it showing, pulse the same setting 0 then 1 one second apart;
gone again = 2 of 2. Then the other cheap resets one start each, to learn which is the smallest that works
(`r.Lumen.ScreenProbeGather.Temporal.ClearHistoryEveryFrame 1` for a moment if it exists; a camera cut). If the
pulse cures it every time: the mod does the pulse by itself a few seconds after the injector attaches and after each
level load, and whenever the inner size changes. Which step runs last must be said first: the pulse has to come
AFTER the injector's first stereo frame, or the stale picture is made after it.

## 2. Things popping in [ID SH2-064]

Tefa, town streets, b087 with last week's three changes on:
- "puddles still pop in late from time to time, but less than before, but i'm not 100% sure about that".
- "things like just buildings, lamp shadows and such they do pop into the puddles, and not like fully, but there
  already is some reflection in the puddles, then it just pop-changes into more reflection seen in the puddle."
- Then, with `r.Lumen.Reflections.Temporal.MaxFramesAccumulated` 32 -> 4 switched live (the setting exists in this
  engine `[verified-live 2026-12-17]`): **"just saw that it's not the puddles, and there is no change at all, it is
  parts of the road where the whole game just like stutters for just a little tiny bit and a reflective part on a
  road changes. maybe it's got something to do with loading and what the 21 sacramnets mod is made for and got
  nothing to do with reflections, and it's worse when i run."**
- With that setting at 4: "there is this grainy shimmer throughout the game world, on certain objects, like rain
  drain pipes that come down from the roof and some walls and some things, they have this almost glittery sparkle
  to them". Whether the sparkle was there before the switch was not asked; the setting is back at the game's 32 and
  stays off (the comment in `sh2vr_devcvars.txt` says so).

So the pop is a short hitch plus a change of a reflective road patch, worse when running: a loading step (a streamed
piece of the town arriving, or the reflected scene's cards being captured in one burst), the same family as the
traversal stutter row [ID SH2-015]. Not a reflection-quality setting. `[reported, n=1 wear]`

NEXT (session alone, pretend headset): run the same streets with the plugin's 5-second lines and the frame-time
recorder; mark each hitch over 20 ms and read what loaded at that moment (the streaming level log, Lumen card
captures that frame). `r.LumenScene.SurfaceCache.CardCapturesPerFrame` 300 (ours since b087) may itself make the
burst bigger: A/B it against 150 at the hitch spots.

## 3. Shadows in the armory [ID SH2-048]

Tefa: "in the armory James or the enemies don't have shadows at all, but strangely it is not the worst, because
lighting does amazing job at everything feeling immersed. another time, let's measure the impact of that".
That is the build's own less-to-draw profile (2): fixed lamps do not redraw shadows for moving things. Not a pass and
not a refusal: the with/without look (`sh2vr_lessdraw.txt` 0 against 2, live) and the saving worn are still owed.

## 4. Puddles: two asks

- "is there ANY way at all to have the reflections always be the good ones, without the game forcing the smudged
  black ones into view when lowering where i look?" Answered in the session: the sharp one is made from what is on
  screen, so it goes when the reflected thing leaves the screen; always-good means ray-traced reflections (about
  3 ms, ruled out) or a sharper fallback (the reflected scene's detail; cost not measured). [ID SH2-035]
- New idea, [ID SH2-065]: "the puddle reflection quality, any chance to just get power lines to show with the
  reflections as they are right now, any chance at all of that happening?" Not judged against the game yet. Thin
  things like wires are normally left out of the rough reflected scene; what it would take: find whether the wires
  are in it at all (the connector: the wire meshes' "affect distance field lighting" and Lumen card flags), then
  either switch them in or draw them into the reflection by a small pass of our own.

## 5. Left as found

`sh2vr_devcvars.txt` restored from `sh2vr_devcvars.txt.bak-2026-12-17-before-double-picture-test` (one comment
updated); `sh2vr_lightshare.txt` removed (the build's default is 1); `UI_Size` back at 2. The game was already
closed when the session went to close it (Tefa switched the headset off). Logs shelved 01:28.

## 6. From the run log (Gold Digger, the same night)

- [ID SH2-040] The syringe from the left hip spot was used in play at 01:13: grip held, hand out of the spot, RT held 1300 ms, health 17 -> 100, the log line says USED `[verified-live 2026-12-17, real headset, n=1]`. The drink right after at full health: not used (health was full), as expected. Tefa was not asked about it.
- Our plugin cost 0.56 to 0.69 ms a frame through the wear `[measured, n=4 lines]`.
