# Play goes on, still in your hands, while it fades to black; the cutscene starts behind it `SH2-139`

Order: 6004
From: the ideas repo, `games/silent-hill-2-remake.md` (<https://github.com/TefMeister/mod-ideas/blob/main/games/silent-hill-2-remake.md>), copied 2026-12-26

`[raw]` · `[looks doable]` *(the start call read in the game's program file 2026-12-25; not tried in the game)*

> "for cutscenes - if they still are janky - can the game keep running PAST the point where a cutscene is supposed to run, so the game is stull controlled while it fades to black, while in the meantime all the glitchy stuff happens behind the game so to speak and it all fades in to a 2d cutscene?" (2026-12-25)

Today our mod hears of a cutscene when its first camera is already on, so the jump has begun by then. This turns it round: the start itself
is held back for about half a second, James stays yours while the picture goes dark, and only in the black is the cutscene let go.

**What it'd take:** every cutscene the levels start goes through one "go" call of the game's cutscene player, which our plugin can catch, hold and make
itself a moment later. Two places inside the game's own code start one without that call; what they are for (a cutscene right after a cutscene?) is not known.
To watch: a level that does something else at the same moment (a door, an enemy put away) does it half a second before the cutscene; an enemy can still
hit James in that half second. Only wanted if build 198's black at once still looks bad.

Verbatim record: [`inbox/2026-12-25-sh2-cutscene-held-back-while-play-fades.md`](../inbox/2026-12-25-sh2-cutscene-held-back-while-play-fades.md)
