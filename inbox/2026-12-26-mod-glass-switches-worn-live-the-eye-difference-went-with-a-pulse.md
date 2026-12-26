# Glass switches worn live by Tefa (2026-12-26 17:00 to 17:40, b199, real headset, an ordinary session, not a lane session)

Board rows: SH2-091 (closed on "7 keep", then the keep withdrawn, see F-700), SH2-156 (new), SH2-155 (closed: "back for the fog"),
SH2-065 (closed: "power lines look awesome"), F-699 (texture limit), F-700 (this).

## What was switched, in order, in ONE game process (started 16:55, never restarted)

| time | switch | Tefa's words |
| --- | --- | --- |
| 17:01 | `sh2vr_glassfix.txt` in (`r.Lumen.TranslucencyReflections.RadianceCache` 1 -> 0) | at the car: the hand shape in the window "still on"; later "7 keep" for the lighter pane |
| 17:08 | `r.SSR.Quality` 3 -> 0 (connector, then `sh2vr_devcvars.txt`) | "the hand shadow was gone though" `[reported, n=1 car]` |
| 17:09 to 17:14 | fog cells 10 + depth 64, then back to 8 / 96 | "back for the fog" |
| 17:14 | `r.Streaming.PoolSize` 6144: REFUSED, stays 4096 by connector and by devcvars | |
| 17:27 | indoors (a kitchen, a tape recorder) | "glass on the cupboard doors is off, looks white basically, and this recorder screen was not illuminated like that before" |
| 17:28 | glass fix file out (RadianceCache 0 -> 1) | "glass is flickering now" |
| 17:31 | `r.SSR.Quality` back to 3 | "still flickering, the glass before this step looked better, just the light reflection on it is flickering" |
| 17:33 | SSR 0 again; `r.Lumen.RadianceCache.ForceFullUpdate` 1 for 3 s, then 0 | "still on, it's like pulsating steadily" |
| after | a save load (not a restart) | "still here. game has not done it before" |
| 17:36 | SSR 3: every value as at the game's start (settings file compared with its backup; only comments differ) | "it is still pulsing. one thing though, whatever you did, made the double/eye difference at the flower shop go away" |

## What this says

- `[reported, n=1]` The glass fix (RadianceCache 0) makes INDOOR glass white (cupboard doors, the recorder's window). Not usable as a default as it is.
- `[reported, n=1]` `r.SSR.Quality 0` removes James's own hand from car glass. Not yet judged indoors on its own from a fresh start.
- `[reported, n=1]` After RadianceCache was switched 1 -> 0 -> 1 inside one run, with every cvar back at its start value: the light
  reflection on glass PULSES steadily, AND the per-eye difference at the flower shop glass (SH2-091's fault) is GONE. A save load keeps both.
- `[hypothesis]` Switching the read off and on re-creates the translucency radiance cache as ONE store that both eyes now write in turn:
  the eyes agree (same store) and it pulses (two views feeding one store alternately). If so, SH2-091's cause is "one store per eye"
  as the 2026-12-22b note says, and the cure wanted is one shared store fed by ONE eye only (or by both with the same probes).
- Not known: whether a full restart brings the eye difference back and removes the pulse (expected; not run).

## Next (a lane session, from a fresh start each time)

1. Restart, flower shop: the eye difference back, no pulse? (confirms the state is run-time only.)
2. In play: RadianceCache 1 -> 0, wait 10 s, -> 1. Eye difference gone + pulse? Measure the pulse period (frames) and the eyes' gap.
3. If yes: find what the off/on changes (the view state's translucency radiance cache state; which view owns it afterwards).
4. SSR 0 alone from a fresh start: the car window, the kitchen cupboards, the recorder, a shop window, a mirror.
5. Rule from today: neither glass switch is flipped during Tefa's play again; each is tested from a fresh start, indoors and outdoors.

## Later the same evening (17:41 onward): the hypothesis above is DISPROVED, and so is the glass fix for what Tefa sees

- `[disproved]` "one shared store, so it pulses": after a FULL RESTART (17:41) Tefa: "eye difference is back, window still pulsating".
  The pulse is not the run-time state of the off/on. It is the kitchen glass ("kitchen one is pulsating"). Own fault: F-701.
- `[reported, n=1]` Fresh run, glass fix switched ON in play (RadianceCache read back 0 by the connector), flower shop:
  "flower shop still has eye difference". So what Tefa sees there is NOT cured by RadianceCache 0; the 2026-12-22 desk
  measurement (the eyes' gap 3.0-3.4 -> 1.1) measured something he does not see as the fault, or only part of it.
- Still unexplained: in the FIRST run, after (cache 1 -> 0 -> 1, SSR 3 -> 0 -> 3 -> 0 -> 3, ForceFullUpdate 1 for 3 s, the fog pair on and off,
  a save load), he saw the eye difference GONE at the flower shop. Which of those did it is not known; none survived the restart.
- The dev settings file was restored byte for byte to its 17:09 backup before the 17:41 run's later tests.

## 18:2x: three more retrace steps, three new rows, Tefa's decisions

- Fresh run (17:41), flower shop, one step per look, each "still here": cache 0 -> 1 again; `r.SSR.Quality` 0; ForceFullUpdate 1 for 3 s.
  Not retraced (the game was closed): SSR back to 3 after those; a save load.
- New rows: SH2-160 adaptive brightness all over the game ("8 hold fully still"); SH2-161 things seen through glass from inside look white
  and see-through (pictured with SSR 0 live); the kitchen pulse clip filed with F-701 (marked "written" by mistake: NO fix exists).
- "9 please save this job for now": the job is prompt AZ in claude-memory next/, started only on his word.
- The dev settings file is byte for byte its 17:09 backup; `sh2vr_glassfix.txt` is out. A copy with today's comment lines:
  `sh2vr_devcvars.txt.bak-2026-12-26-evening-with-todays-notes` in the profile.
