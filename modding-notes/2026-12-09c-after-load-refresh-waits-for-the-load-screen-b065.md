# 2026-12-09c: the after-load light refresh waits for the load screen to go (b065; /pd, Opus, no game run)

Row `[ID SH2-035]`. **The game was not launched, and nothing here has been run.** b065 is built, installed and saved
(`builds.py`: Eye fix/v0.1.0-b065, `sh2vr.dll` 3e144eda...); undo: `bash dev-archive/native/tools/build.sh --undo
"/d/SH2 builds/_backup-2026-12-09-1857-before-sh2vr-deploy"` (back to b064).

## 1. The fault (from 2026-12-09b, /lm, n=1)

lightfresh refreshes both eyes' far-light store 2 s and 10 s after the player (the pawn) appears. The pawn already
exists behind the "PRESS ANY BUTTON TO PLAY" screen, so a player who waits there gets all the after-load refreshes
behind it, and play started with both eyes dark (15 against 48 at the town board) until a refresh by hand.

## 2. What marks that screen `[inferred-static 2026-12-09]`

Read from the program file on disk (`dev-archive/recon/2026-12-09c-load-screen/classnames.py`):

- the game has one native load-screen class, **`USHLoadingScreenWidget`** = `Class /Script/SHProto.SHLoadingScreenWidget`.
  Its stored neighbours: `GetDeathReason IsDeathReload OnShowHint BackgroundMovie_img HintText_lbl LoadingHints
  HintMaxTime`, i.e. the load screen with the background movie and the hint text.
- the same naming holds for a class we already use live: `USHInGameMenuWidget` = `SHInGameMenuWidget`, the pause menu
  `[verified-live 2026-12-04]`, so the path form is right.
- other names seen, not used: `USHGameplayFadeWidget` (the play fade), a start-game panel's fields
  (`OnShowPressA`, `LoadScreenWidget`, `LoadScreenOverlay`, `MinInputTimer`), a save settings class's `LoadWidgetClass`.

**Not established:** that the "PRESS ANY BUTTON TO PLAY" prompt is drawn by THIS widget (it might be a blueprint child
of it, which still counts, or a separate widget, which would not). b065 logs the evidence (section 3).

## 3. What b065 does `[compile-verified 2026-12-09]`

`lightfresh.cpp`, settings in `settings.h` (`LIGHTFRESH_WAIT_FOR_LOAD_SCREEN`, `LOAD_SCREEN_WIDGET_CLASS`,
`LIGHTFRESH_SCREEN_MAX_HOLD_S`, `LIGHTFRESH_WIDGET_LIST_MAX`):

- at a load (the pawn appears) and once a second after: is an `SHLoadingScreenWidget` in the viewport AND visible?
- up: anything waiting is held (a refresh behind it does nothing), the second refresh cancelled. Log:
  `lightfresh: the load screen is up with the player there: the refreshes wait for it to go`.
- gone after being up: the store refresh 2 s later and again 10 s later. Log: `lightfresh: the load screen went away
  after about N s ...`, then `... refreshed (the load screen went away)` and `(the world settled after the load screen)`.
- never seen up (a quick press, or the class is not the prompt): exactly as b064 (2 s and 10 s after the pawn).
- the class not known to the engine: said once, never looked up again (a failed lookup walks every object, ~85 ms).
- up longer than 300 s: let go by time, one refresh, said in the log (a wrong class that lingers on screen must
  never stop the refreshes for good).
- at each of a run's first 8 loads one line lists the widget classes on the screen:
  `lightfresh: at this load N widget(s) on the screen: ...`. If the prompt is some other widget, its class is in that line.

## 4. The test (pretend headset, /lm), and what each outcome means

Continue from the main menu, wait 40 s on the PRESS ANY BUTTON screen (check the picture first: the words blink),
ONE Enter, then `eyematch.py` and the brightness at the town board. Read the log's `lightfresh:` lines.

| what the log and the picture say | meaning |
| --- | --- |
| "load screen is up" at the load, "went away after about 40 s" after the press, refreshes after it, brightness ~48 both | fixed |
| no "load screen is up" line; the widget list names another class while the prompt shows | the prompt is another widget: put its class in `LOAD_SCREEN_WIDGET_CLASS` (one line), b066 |
| "went away" long before the press (seconds after the load) | the widget leaves the screen before the prompt: same as above, use the class the list shows |
| "went away" right but still dark | the refresh after the screen is not enough: try the first refresh later (AFTER_LOAD_S 2 -> 4) before anything deeper |
| "let go by time" while playing | the class lingers visible in play: stop and read why before shipping |
