# 2026-12-18b (/lm, Fable, the pretend headset, Tefa asleep; b092 -> b096): the pack's main.lua stops loading before its last section; the glimmer is a white-hot pipe in the right eye; no setting puts a wire in a puddle

01:36 to 02:05, six starts on the pretend headset with VR Bench. Follows
`2026-12-18-the-double-picture-is-in-the-reflections-and-the-vault-frame-is-a-one-frame-late-turn.md`.
Installed at the end: **b096** = b088's scripts + b089's C++ (the hand-back reorder, the probe, the offset watch, a log
door for the scripts). Tools: `dev-archive/recon/2026-12-18-vault-frame/vbvault.py`.

## 1. main.lua never finishes loading `[verified-live 2026-12-18, n=1 start with line markers; the cause read in the file]`

Markers put into the installed copy of `scripts/main.lua` (one custom event every 250 lines, sent to our log) arrived
for the first line and for lines 580 to 3658, and NOT for the end of the file. Between them, at line 3755:
`reticule.registerCustomTargetCallback(function() ...`. `libs/reticule.lua` has no such function (its `M.` list: setHidden,
setDistance, setScale, setTargetMethod, ...), so the call is a call of nil, the script stops there, and the injector
writes nothing about it to `log.txt`.

Everything below that line has therefore NEVER RUN in this install (the file is as bundled on the first commit of the
pack, `e70b4fb`; the two libraries do not match):
- the `on_post_engine_tick` block: the weapon's aim transform ("This is what aims the ranged weapons"), and the
  every-tick `recenter_view` + `View:OverrideControlRotation` that last night's note took for the head's hand-over;
- the door push by hand (`collision.registerContactCallback` -> `AddPhysicForce`), which may be why the double doors
  "work weird" (the board's double-doors row) `[hypothesis]`;
- whatever follows to the end of the file (not read).
The `on_pre_engine_tick` callback registered just above (line 3658: the mag-eject clone, the turn-to-the-view snap,
the cutscene state) does run.

So b090 to b095's script changes all sat in dead code: they changed nothing, and Tefa's "a few frames longer" (b090)
and "better somehow" (b091) were not caused by them `[measured: the block's tick count read nil in b094 and b095]`.
NOT changed tonight: making that section run would switch on a second head hand-over, the pack's own weapon aim and the
door push all at once, unworn. That is Tefa's decision and a job of its own (which of it do we want; what do our C++
ports already do instead).

Also learned about the injector's Lua `[verified-live 2026-12-18]`:
- `print()` from a script does NOT reach `log.txt` (the pack's own "Current max save slots" line is not there either).
- `io.open` gives nothing: b092's trace file was never made (and the pack's `shotgun_pump_diag.txt` does not exist).
- Scripts do not share plain globals (a global set in main.lua read nil in sh2vr_bridge.lua); `require`d libraries are
  shared.
- A script's way into our log: `uevr.params.functions.dispatch_custom_event("sh2vr_say", text)`; the plugin writes it as
  `lua: <text>` (bridge.cpp, b093, kept in b096).

## 2. Where the head's turn is really handed over at a move's end [ID SH2-008] `[inferred-static 2026-12-18]`

`libs/input.lua`: `updateIsDisabled()` runs the `recenter_view` callbacks the moment input stops being disabled (a move
ends): `M.resetView()` (decoupledYaw = nil, bodyRotationOffset = 0) and the injector's `recenter_view`; the view
direction is then set again by `setPlayerControllerRotation` (`pawn.Controller:SetControlRotation(decoupledYaw +
bodyRotationOffset)`) on a later tick. That is the measured picture: the injector's offset changes in one tick and the
game's camera follows one frame later. The cure belongs THERE (the recentre and the new control direction must land in
the same frame: set the control direction in the same call as the recentre, or hold the recentre until the tick after
`decoupledYaw` is set again). Not built tonight: it needs that library read through (decoupledYaw, body yaw, the aim
methods) and a vault to prove it on.

A vault could not be made on the pretend headset tonight: James teleported to the window Tefa vaulted (x -9806,
y 31141 <-> 31310, the town; the level streams in after a teleport from the town start, 208 m) and Quest A pressed
through VR Bench six times at y 31125 to 31178: "pressed: Quest A" each time, no move. He faced yaw 19 (the window needs
+-90), and neither VR Bench's right stick nor the simulator's head yaw turned him or his walking direction
`[measured: walked heading 19.1 and 16.4 with the head at 0 and at -70 degrees]`. Kept for the next try: our named save
`east-city-window-vault` (a copy of Tefa's save of 00:48, James 5.8 m from that window).

## 3. The glimmer on the water pipe (Tefa's clip `VirtualDesktop.Android-20261218-004646-0.mp4`) `[read, every frame of the last second]`

In the RIGHT eye's half of the clip, a narrow alley with a brick wall: the thin pipe running down the wall is a
blown-out pure white line from top to bottom; the wall, the bracket and the sky beside it look normal. In the left eye
the same pipe reads a pale grey. So it is not a sparkle of the whole picture: one thin metal object answers with a
full-bright reflection, far more in one eye. Fits the double picture's home (the reflections, the right eye) and our
`r.Lumen.Reflections.ScreenTraces 0`: a thin shiny pipe's reflection rays miss the rough stand-in of the town and hit the
sky `[hypothesis]`. Picture: `dev-archive/recon/2026-12-18-vault-frame/pipe-right-eye.jpg`. NEXT, the real headset on
(it may show on the pretend headset too: not tried, the spot is not known by coordinates): stand at a drain pipe, one
switch at a time: `r.Lumen.Reflections.ScreenTraces 1`, `r.Lumen.Reflections.MaxRoughnessToTrace` 0.4 -> 0.2,
`r.Lumen.Reflections.Allow 0` (gone = it is the reflection).

## 4. Power lines in the puddles [ID SH2-065]: the settings try is done, nothing `[measured 2026-12-18, pretend headset, n=1 spot]`

The town start, the road under the wires (the wires fill the sky in the picture). With the road made a near mirror
(`r.Lumen.Reflections.SmoothBias 0.75`) and then with every small-thing limit lifted on top
(`r.AOGlobalDistanceField.MinMeshSDFRadius` 20 -> 0, `...MinMeshSDFRadiusInVoxels` 0.5 -> 0,
`r.LumenScene.SurfaceCache.MeshCardsMinSize` 10 -> 1, `r.Lumen.TraceMeshSDFs.TraceDistance` 180 -> 3000; all five exist
and took): the poles, the fence and the sky stand in the wet road, no wire in either picture; 12.75 ms both ways.
Pictures `dev-archive/recon/2026-12-06-puddles/pud/pl_base.png`, `pl_compare.jpg`. All put back.
This agrees with the reader's study: no setting does it. What is left is the fat invisible stand-in (a real actor
spawned by the plugin where each wire hangs; the connector's spawn makes an unregistered object, not tried) or a pass
of ours. Not built tonight.
