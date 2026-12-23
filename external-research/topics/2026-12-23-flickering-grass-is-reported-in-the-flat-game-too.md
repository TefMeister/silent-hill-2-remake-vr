# Flickering grass is reported in the flat game too, and blamed on its lighting (F-489)

**Status:** 🆕 new · **Priority:** medium. For F-489: tree leaves and a wooden post near the start flicker while James walks,
seen on the monitor with the pretend headset (2026-12-20).

Read online on 2026-12-23. All `[reported 2026-12-23]`.

- **Wccftech**, passing on Digital Foundry's look at the PC version, describes flickering grass and ties it to the game's
  Lumen lighting: <https://wccftech.com/silent-hill-2-remake-pc-is-yet-another-unreal-engine-case-of-stutter-struggle/amp/>.
- A tweak mod for the game says its switch for Lumen cures flickering foliage, at the price of light leaking in near windows. The
  exact page was not confirmed, so it is not linked.
- **No setting was found that anybody has shown to cure it without that price.**

## What it means for us

Two different faults may be sharing one name: a flicker the flat game has, and one that VR adds (each eye drawn at its own
moment, or one eye's history used for the other). The first cannot be cured by fixing our eye timing.

## Next step it unlocks

One cheap run before any more work on F-489: the same spot, **flat, with UEVR not loaded**, same graphics settings, ten seconds
of video.

- **It flickers flat:** the game's own fault. Then the question is only what each Lumen setting costs and what it breaks.
- **It is steady flat:** ours or UEVR's, and the web has nothing on it. Compare the two eyes frame by frame.

Ray tracing in hardware stays off either way (Tefa, 2026-11-22); this is about the software lighting.

## UEVR, for the record

- praydog/UEVR (2026-08-30), SH2R-UEVR (2024-11-30) and PureDark's build (2026-10-30): unchanged.
- joeyhodge's fork: 2026-12-14, 12-18 and 12-19 releases, all about running through OpenVR as well as OpenXR and about Unreal 5.9. One
  commit cures reflections missing in the right eye on Unreal 5.9's flat mirrors; it only **looks** like our F-491, and this
  game is on an older Unreal `[hypothesis]`.
