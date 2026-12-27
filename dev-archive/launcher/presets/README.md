# Picture presets (rough draft, 2026-12-27) [SH2-167]

Tefa, 2026-12-27: "for our installer i do want to have a manual INI that people can mess around with if they want to, or have
presets like Weak, Mid-tier, strong, Beefy, Max"; "make rough presets already, considering our pc the Beefy tier".

Five files in the mod's settings-file format (`name value`, `#` comments). **None is tested as a set, none is worn, the
launcher does not offer them yet.** `Beefy` changes nothing (it is the mod as it is on our RTX 5080).

| preset | meant for | what it changes |
| --- | --- | --- |
| Max | a card with room to spare | upscaler at Quality, reflections and bounce grid at the game's own values, view distance 2, sharper lamp shadows |
| Beefy | our PC | nothing |
| Strong | a step below | coarser fog grid, the game's view distance, slightly fewer bounce rays, no moving-thing shadows from fixed lamps |
| Mid-tier | two steps below | upscaler at Performance, simpler light on see-through things, no far bounce store, no contact shading |
| Weak | the floor | all of Mid-tier, simple reflections, no bloom, plainer and smaller shadows, thinner plants; the bounce light off is left as a commented last resort |

What they are built on: one spot (the lookout car park), standing, one reading a line (modding-notes/2026-12-26c).
What is missing before they can ship: each set measured as a set at four places, each one worn, the launcher's choice box
and the copy step, and the two levers these files cannot reach: the game's own quality menu (its levels are NOT the engine's
`sg.` groups: setting those did nothing, 2026-12-27) and the headset's picture size.

**Added 2026-12-27 04:50:** one more lever was found after these were written, with its own switch file (not a line of these files):
`sh2vr_farstore.txt` holding a number N = the bounce light's far store refreshed in one frame of N. On the pretend headset the frame
was 0.4 ms shorter at 2, 0.6 at 4, 0.9 at 8, the standing picture unchanged; nobody has worn it. Meant for Strong (2), Mid-tier (4),
Weak (8) once Tefa has judged it moving and with the flashlight. And by the step tables of four places: the fog is the second lever
(0.7 to 2.2 ms), shadows only matter in open sunlit places, reflections cost nothing at the mod's settings.

**Added 2026-12-27 (afternoon):** the launcher now offers the five (its window, or `--strength <name>`; `src/choices.h`): the chosen
file is copied to the profile as `sh2vr_devcvars.txt`, the settings file its "Open my settings file" button opens, and copied
again only when the strength changes (the file it replaces is kept beside it). Strong, Mid-tier and Weak got the day's biggest
single find, `r.Atmosphere.Quality 0` (a plainer sky, about 1.5 ms on our PC; note 2026-12-27b). Still rough: no set is measured
as a set or worn. The game's own quality menu can be set by a file after all (GameUserSettings.ini's GFXSettings line; Low is
1.6 ms under Medium, High 1.3 over), which the launcher does not do yet.
