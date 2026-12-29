# Health as hearts, shown on the left hand `SH2-186`

Order: 6021
From: the ideas repo, `games/silent-hill-2-remake.md` (<https://github.com/TefMeister/mod-ideas/blob/main/games/silent-hill-2-remake.md>), copied 2026-12-29

`[raw]` · `[not judged]` — *not checked against the game or our mod*

> "also an idea to have in the game, twisted mod, to have health as hearts, a syringe gives one more heart and a health drink restores 25% of overall hearts (when taking damage, the heart turns black, one normal enemy attack depletes half a heart, one heavy attack a full heart). we have to add a med kit to the game that restores full health. hearts will have to show on the left hand i think as James gets hit or when at 30% or less of health left, then they always stay on, one heart or less left needs to faintly pulsate to dark red and back."

Verbatim record: [`inbox/2026-12-29c-sh2-health-as-hearts-and-a-med-kit.md`](../inbox/2026-12-29c-sh2-health-as-hearts-and-a-med-kit.md) · The Twisted Nightmare only (`SH2-146`).

| what happens | the hearts |
| --- | --- |
| any attack by a normal enemy | half a heart turns black, never more (Tefa 2026-12-29) |
| a boss's normal attack | half a heart |
| a boss's heavy attack | a full heart; bosses only, the first one is Pyramid Head (`SH2-188`) |
| a health drink | one heart comes back (Tefa 2026-12-29: "a health drink gives one heart"; replaces 25 %) |
| a syringe | one more heart, for good, AND full health: every heart comes back (Tefa 2026-12-29: "syringe, adds 1 for good and full health as well", [`inbox/2026-12-29h-sh2-a-syringe-also-gives-full-health.md`](../inbox/2026-12-29h-sh2-a-syringe-also-gives-full-health.md)); it can be taken along and used later ("can be taken along", same day) |
| a med box or a first aid box on a wall (`SH2-187`) | 3 hearts come back (Tefa 2026-12-29; replaces full health) |
| at the start | James has 1 heart (Tefa 2026-12-29) |
| James is hit | they show on the left hand, then fade with the HUD |
| half a heart left | they stay on and pulse faintly to dark red and back (Tefa 2026-12-29; replaces "30 % or less" and "one heart or less") |

**What it'd take:** read James's health and tell a normal attack from a heavy one; set what an attack takes and what the two medicines give; draw the hearts on the left hand
(the gun ammo and weapon pieces our plugin already draws in the world are the pattern). Known so far: James has a health part our scripts reached (its god mode switch). Not looked at: where the game
decides the damage of each attack, and the red of its own low-health screen beside the hearts.
**Tefa's answers, 2026-12-29:**

> "1 James starts with 1 heart, which fades with the hud and only stay on and pulse faintly when half a heart left. 2 add one for good, so they have to be hard to find, one for each "level" in the game, like one in the town, then 1 in wood side apartments, then 1 in Blue creek apartments. first syinge has to be in the pharmacy on Saul street."

Verbatim record: [`inbox/2026-12-29d-sh2-hearts-the-two-answers.md`](../inbox/2026-12-29d-sh2-hearts-the-two-answers.md)

**What follows from it (Claude's reasoning, nothing decided, nothing checked in the game):**
- With 1 heart, two hits kill James at the start. One hit alone never does before the first Pyramid Head fight (Tefa 2026-12-29: "otherwise it can get frustratingly hard").
- Tefa: "we'll probably need to tweak this system a bit": every number above goes in ONE settings list.
- A drink gives back one heart ([`inbox/2026-12-29e-sh2-a-health-drink-gives-one-heart.md`](../inbox/2026-12-29e-sh2-a-health-drink-gives-one-heart.md)), so half hearts are the smallest step to draw. With 1 heart a drink heals James fully; the med kit only beats it once syringes are found.
- A syringe is a rare find now: the game's own other syringes become health drinks (decided by Tefa 2026-12-29, `SH2-187`), in The Twisted Nightmare only.
- One syringe for each part of the game. Named by Tefa: the town (the first one, in the pharmacy on Saul Street), Wood Side Apartments, Blue Creek Apartments. The later parts are not named yet.
