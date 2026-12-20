# 2026-12-20 reader: what links the two leaves of a double door (flower shop) [SH2-085]

Static only; nothing launched or attached. No reflection, SDK or usmap dump exists in the repo (the 2026-12-09 reader
said so too), so everything below comes from the exe (UE 5.1): its reflected names (ASCII), its bind names (UTF-16) and a
disassembly with capstone. The flower shop's own Blueprint graph sits in the paks and was NOT read.

1. **No link property.** I listed every reflected name of USHDoorMovementComponent, USHDoorMovementBaseComponent and
   ASHDoubleDoorSD (the native class above the `_SD_BP`). None is a partner, other, sibling, linked or paired door
   `[read: strings]`. `OpenBothSides` and `OtherSideOpenedAngle` mean swinging through to the other side of the frame,
   not the other leaf `[inferred-static]`. The double door holds only Left*/Right* meshes, movements, pre-hit detectors,
   plane-side detectors and Ak (sound) components.
2. **The one native tie only reads.** ASHDoubleDoorSD binds one handler, `ProcessDoorAlphaChanged`, to both movement
   parts (this+0x390 and +0x398, delegate at +0x118; the bind code is at 0x142b3f500). The handler (0x142b3bd40) calls a
   virtual function (+0x488, most likely GetCurrentDoorState) on each leaf. It combines the two answers into one door
   state: both Open = Open, both Close = Close, otherwise Middle. It hands that state to the component at +0x380
   (vfunc +0x4b0, most likely the sound or portal part) only when the state changes. It never moves a leaf
   `[inferred-static: disassembly, n=1 read]`.
3. **So the cause is one of these, cheapest check first:**
   - **a. Our own code** `[hypothesis]`. doorpush.cpp tests EVERY near leaf against EVERY hand (box + 4 cm) and pushes
     each leaf it is inside. If the same second's log has a `hand on RightDoor...` line, our push closed the right leaf.
     Fix: push only the leaf whose box the hand is deepest in, one per hand.
   - **b. Leaf against leaf** `[hypothesis]`. USHDoorMovementBaseComponent binds `ProcessMeshHit` to its leaf mesh. A
     swinging left leaf that touches the right leaf would knock it with HitForceMod. Whether the two swings overlap
     depends on the hinge geometry, which I cannot settle without seeing the game.
   - **c. The flower shop Blueprint, or the doors manager** (USHDoorsManagerComponent: `EnsureDoorActorClosed`,
     `SetDoorActorFrozen`, `RegisterDoorActor`) `[hypothesis, unread]`. If neither a nor b explains it, this is the game's
     intended behaviour for this one door.
4. **The lever to push one leaf alone, if it is b or c:** `SetDoorFrozen(true)` on the leaf the hand is NOT on, for the
   length of the contact, then `SetDoorFrozen(false)`. Both `SetDoorFrozen` and `IsDoorFrozen` are reflected UFunctions
   on the movement component (property `bIsDoorFrozen`) `[read: names]`. Unknown and to measure: whether freezing a leaf
   blocks the other leaf's swing in case b. `AddActorToTraceIgnoreActors` cannot separate them: it works per actor, and
   both leaves belong to one actor.
