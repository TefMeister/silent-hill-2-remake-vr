# 2026-12-29, reader: how the game lets James take a loose pickup, and what runs when he does [SH2-151]

From: the /lm session's one background reader. Desk work: the exe on disk, the mappings file, COPIES of save files. Nothing launched,
no connector. Scripts: `dev-archive/recon/2026-12-29e-pickup-reading/`. Everything read from the exe's code is `[inferred-static]`
(read, never seen running); only counts and names from files are `[measured]`. Addresses are `exe+X`, offsets are hex.

**Short answer.** The ray starts at James's own **Camera part** and points where that part points (not the camera manager, not the
control rotation directly, not the pawn). "Can be taken now" is icon State **2, Focused**. The take starts when a SECOND ray, fired only
at the press, hits the pickup; there are native callable functions that start it without a button (section 3). `CollectItem` adds the
item; the byte `bWasCollected` on the pickup itself makes it vanish and stay vanished, in a save row under the pickup's own id.

## 1. The ray

- Start and direction are set each tick by exe+2AB8CB0, the only caller of the setter exe+2ACF050 `[inferred-static]`:
  direction = the forward of `SHCharacterPlay.Camera` (+668); start = that part's place, slid forward along its own line until level
  with James's `View` part (+658); if that would be backwards, the Camera part's place itself.
- They sit in the detector (`RaycastDetector`, James +698) as plain doubles: **start at +318, direction at +330** (3 each). Not
  reflected, so read them as memory. This is the quickest live check of where the ray really goes with the headset on.
- Two rays, same start and direction:
  | ray | channel | when | length | blocked by |
  | --- | --- | --- | --- | --- |
  | Hover | 14 | every tick (exe+2AD3DA0) | `Hover.Range` +1C0 | a set of blockers at +458, `IsHoverBlocked` |
  | Interact | 15 | only at the press (exe+2AD1710) | `Interact.Range` +2E8 | a set of blockers at +470, `IsInteractBlocked` |
- The live finding "the camera manager is about 1 m behind James and does not turn with the head" is about another object. Whether
  the Camera part follows the head under UEVR is NOT known from the exe: read +330 live.

## 2. The icon's State (`ESHInteractionIconState` `[measured, mappings file]`: 0 Hidden, 1 Visible, 2 Focused, 3 Used)

Written by the pickup's `InteractionManager` in exe+2AF5490 `[inferred-static]`:

| State | when |
| --- | --- |
| 0 | the manager's detection is switched off, or James is not inside the pickup's proximity ball |
| 1 | James is inside the ball, but the Hover ray is not on the pickup |
| **2** | inside the ball AND the Hover ray (channel 14) hits the pickup's box |
| 3 | this pickup's interaction is running |

So our gun at 1 = close enough, not looked at. The matchbox at 2 = everything right for a press EXCEPT what only the press tests:
the Interact ray, its block, and James's hands being free.

## 3. What the press does, and how to start it without one

Press (`Input.Interact`, handler exe+2AAF5F0) -> Interact ray -> the pickup's detectable part tells its manager -> exe+2AF39D0.
The manager goes on only if ALL hold `[inferred-static]`: channel 15; no interaction running on it; its detection on; its entry valid
and enabled; the one who looked is the one inside the ball. Then:

manager -> `James.TryStartInteraction(interaction)` -> each of James's `InteractionSlots` (one: `GenericSlot`, +6A0) ->
`InteractionGeneric.TryStartInteraction(slot)` -> `GenericSlot.ProcessInteractionRequest(interaction)`; refused if either is busy.
The pickup then hears "grabbed" (exe+2B1D9B0): it notes `InteractingCharacter`, turns its own detection off (which also ends the
interaction), and hands itself to `James.Items` (exe+2AC8660), which refuses if `ItemExecutive` (+F8) is already set, else:
- `ForceGrabOnly` on, or the row is in `SkipInvestigationItems` -> `SHItemGrabExecutive` (just picks it up);
- otherwise -> `SHItemInvestigationExecutive` (the full close-up look, first time only).

**Ways in without a button.** All native; parameters read from the exe's own function records. None has been called yet.

| call | on | does | watch out |
| --- | --- | --- | --- |
| `RequestCollectItemWithNotify(World, RowName) -> bool` | `SHItemsStatics` (static) | bag + on-screen note, quantity 1 | knows no pickup: remove ours yourself. Returns false for a one-only row he already has |
| `RequestCollectAndInvestigateItem(World, RowName) -> bool` | same | the same with the close-up look | same |
| `CollectItem(RowName, Quantity, AddNewItemFlag)` | `James.Items` | bag only, no note | same |
| `TryStartInteraction(InteractionSlot) -> bool` | the pickup's `InteractionGeneric`, slot = `James.GenericSlot` | the game's own take, with the grab or the look | see below |

About the last one: it skips the ray, the ball and the manager. The manager is what ends an interaction, and it will not know this one,
so call `StopGenericInteraction` (one byte, 0 = Finished) on the same part right after, or the slot stays busy and James can use nothing
else `[inferred-static, the likely trap]`. The two functions are registered on the interface classes `/Script/SHProto.SHInteraction` and
`/Script/SHProto.SHInteractionGeneric`, not on the part's own class `[inferred-static]`; a search by name on the part may therefore miss
them `[hypothesis]`. The slot argument is 16 bytes (object, interface pointer); the native code only uses the object.
The manager, the slot and the pickup have no plain "take me" function of their own; `SHItem.Equip` was not read.

For a gun taken by hand in VR the first row fits best: James's own animation is not wanted there `[opinion]`.

## 4. The end: bag, vanish, stay vanished

- One function does it, exe+2B0CF70, called by both executives `[inferred-static]`. In order: `CollectItem` (native exe+2AC1E30) with the
  pickup's row and `Quantity` (or each of `DifferentItemsToCollect`); the on-screen note; **`bWasCollected` = 1** (pickup +399);
  `SetItemDisabled(true, itself)`; the Blueprint event `Collected`. It does nothing if `InteractingCharacter` is empty.
- Disabled = hidden and detection off (exe+2B165B0). The actor is not destroyed there.
- `bWasCollected` is marked SaveGame; when a pickup comes up again with it on (or with `Quantity` 0 or less) it disables itself at once
  (exe+2B0BA80). `WasCollected()` reads it. A run-time pickup starts with `Quantity` 1.
- In the saves `[measured, 13 files]`: one row per pickup, keyed by a 16-byte id, with its place and `bWasCollected`. Prison saves 78 rows,
  34 taken; `road-sawmill-gate` 4 rows, 1 taken, with the woodwork key in `SkipInvestigationItems`; `mannequin-room-door` 8 rows, 0 taken.
- James's side, in the same save: `CollectedItems` (row + amount) and `SkipInvestigationItems` (rows already seen once).
- For OUR gun: `sh2-149-killed-marks` holds the same 8 rows and no row for a pickup of ours `[measured]`; I do not know whether one was
  lying there when it was saved. A pickup made at run time has no id, as with the spawners, so expect no row `[hypothesis]`.
  The game's own answer to that is `SHItemSpawner` (`ItemToSpawnData`, `SpawnRuntimeItem()`, save-marked `bShouldRespawnItem`,
  event `RuntimeItemCollectedEvent`) `[fields measured, behaviour not read]`.

## 5. Why E and pad A may have done nothing at the matchbox, cheapest check first

1. `IsInteractBlocked()` on James's `RaycastDetector`. James's control modes 2 and 3 (exe+2ACE2C0) put both blocks on. But a blocked
   Hover should not give State 2, so this fits only a block set on Interact alone `[inferred-static]`.
2. `GenericSlot.ActiveInteraction` and `Items.ItemExecutive`: both must be empty.
3. `CanBeDetectedByActorOnChannel(James, 15, distance)` on the pickup's `InteractionDetectable`: is the press channel open on it at all?
4. If all of these are clear, the press most likely never reached the game `[hypothesis]`. Proof: call `TryStartInteraction` as above; if that
   takes the matchbox, only the key was missing.

## Not read
Whether the Camera part follows the head; the Blueprint side of `ItemBase_BP_C` (the mappings file holds native classes only); how the
ray's hit is filtered (box shape, `LimitDetectionRange`); the grab's animation and which moment in it collects; `SHItemSpawner`'s code.
