-- sh2vr_bridge.lua -- the two-way line between the Lua pack and the C++ plugin (sh2vr.dll) while both run.
-- Lua -> plugin: every 200 ms (the pace ik.lua used) the answers the pack's modules still decide: whether the
--   hands should be hidden (UI open, montage), whether each arm is animated by the game's own mesh (cutscenes),
--   which grip pose each hand holds (attachments / accessories: "-" none, "+" the default grip, else its name)
--   and how many hand montages have ended (the C++ finger poses re-pose on a change), one custom event "sh2vr_flags".
-- plugin -> Lua: the plugin names the objects it made (the IK arm mesh) with Lua events; the pack's modules that
--   hang things on them (attachments, melee) read SH2VR_IK_MESH_NAME through ik.getCurrentMesh().
-- 2026-10-31 evening: plugin -> Lua "sh2vr_grips" ("L=1;R=0"): the REAL grips. The plugin's button layer keeps the grips from
--   the pad, so the shotgun / rifle reloads and the pump / bolt below read SH2VR_GRIP_L instead of the pad's LB.
-- 2026-12-22: plugin -> Lua "sh2vr_shot" ("Shotgun" / "Rifle"): the plugin's trigger fired that gun; its pump / bolt is owed.
--   Lua -> plugin "sh2vr_gate" ("gate=1"): a pump or bolt is owed; the plugin's lowered trigger waits for it.
-- 2026-12-04: plugin -> Lua "sh2vr_light" ("hand" / "head"): where the flashlight is; sets the pack's Light Location.
local uevrUtils = require("libs/uevr_utils")
local handsAnimation = require("libs/hands_animation")

local LEFT, RIGHT = 0, 1   -- Handed.Left / Handed.Right
SH2VR_IK_MESH_NAME = SH2VR_IK_MESH_NAME or nil
SH2VR_GRIP_L = SH2VR_GRIP_L or nil   -- nil until the plugin speaks: the scripts then read the pad as before
SH2VR_GRIP_R = SH2VR_GRIP_R or nil
-- 2026-12-23 (SH2-107): the name of the plugin's own gun in hand on the shotgun's class ("sawnoff"), nil = none:
-- shotgun_pump.lua and shotgun_reload.lua then see no shotgun in hand
SH2VR_NEWGUN = SH2VR_NEWGUN or nil

-- the pump / bolt gate, from the pack's own modules (main.lua required them first; require hands back the same table)
local okPump, shotgunPump = pcall(require, "shotgun_pump")
local okBolt, rifleBolt = pcall(require, "rifle_bolt")
local function gateShut()
	local shut = false
	if okPump and shotgunPump ~= nil and shotgunPump.isBlockingFire ~= nil then
		pcall(function() shut = shut or shotgunPump.isBlockingFire() == true end)
	end
	if okBolt and rifleBolt ~= nil and rifleBolt.isBlockingFire ~= nil then
		pcall(function() shut = shut or rifleBolt.isBlockingFire() == true end)
	end
	return shut
end
local gateSent = nil
uevrUtils.registerPreEngineTickCallback(function(engine, delta)
	local shut = gateShut()
	if shut ~= gateSent then
		gateSent = shut
		pcall(function() uevr.params.functions.dispatch_custom_event("sh2vr_gate", "gate=" .. (shut and "1" or "0")) end)
	end
end)

local function flag(v)
	if v == true then return "1" end
	return "0"
end

local function grip(hand)
	local a = handsAnimation.getEffectiveAttachment(hand)
	if a == nil or a == false or a == "attachment_none" then return "-" end
	if a == true or a == "" then return "+" end
	return tostring(a)
end

local montagesEnded = 0
uevrUtils.registerUEVRCallback("on_module_montage_change", function(montageObject, montageName, label, animInstance)
	if montageName == nil or montageName == "" then montagesEnded = montagesEnded + 1 end
end)

local said = false
uevrUtils.setInterval(200, function()
	local hidden = uevrUtils.executeUEVRCallbacksWithPriorityBooleanResult("is_hands_hidden")
	local animLeft = uevrUtils.executeUEVRCallbacksWithPriorityBooleanResult("is_hands_animating_from_mesh", LEFT)
	local animRight = uevrUtils.executeUEVRCallbacksWithPriorityBooleanResult("is_hands_animating_from_mesh", RIGHT)
	local data = "hidden=" .. flag(hidden) .. ";animL=" .. flag(animLeft) .. ";animR=" .. flag(animRight)
		.. ";gripL=" .. grip(LEFT) .. ";gripR=" .. grip(RIGHT) .. ";mont=" .. tostring(montagesEnded)
		.. ";gate=" .. flag(gateShut())
	local ok, err = pcall(function() uevr.params.functions.dispatch_custom_event("sh2vr_flags", data) end)
	if not ok and not said then
		said = true
		print("[sh2vr_bridge] dispatch_custom_event is not available: " .. tostring(err))
	end
end)

uevr.sdk.callbacks.on_lua_event(function(eventName, eventData)
	if eventName == "sh2vr_grips" and eventData ~= nil then
		SH2VR_GRIP_L = string.find(eventData, "L=1", 1, true) ~= nil
		SH2VR_GRIP_R = string.find(eventData, "R=1", 1, true) ~= nil
		-- 2026-11-16: the left trigger too (nil from an older plugin: the pump then works as before, without LT)
		if string.find(eventData, "LT=", 1, true) ~= nil then SH2VR_TRIG_L = string.find(eventData, "LT=1", 1, true) ~= nil end
		-- 2026-12-22 (SH2-103): the plugin holds the long gun in two hands (the drawn left hand is ON its front): the pump
		-- takes that as "the hand is on the pump", wherever the real controller is
		if string.find(eventData, "TH=", 1, true) ~= nil then SH2VR_TWOHAND = string.find(eventData, "TH=1", 1, true) ~= nil end
	elseif eventName == "sh2vr_bolt" and eventData == "unlock" then
		-- 2026-11-01: the right hand worked the rifle's bolt (rhbolt.cpp): the pack's bolt unlocks as if pulled
		if okBolt and rifleBolt ~= nil and rifleBolt.unlockFromPlugin ~= nil then
			pcall(function() rifleBolt.unlockFromPlugin("the right hand (sh2vr)") end)
		end
	elseif eventName == "sh2vr_shot" then
		-- 2026-12-22 (SH2-103): the plugin's trigger fired a long gun: its pump / bolt is owed from now (the pack's own
		-- after-shot hook does not run for the plugin's shot)
		if eventData == "Shotgun" and okPump and shotgunPump ~= nil and shotgunPump.lockFromPlugin ~= nil then
			pcall(function() shotgunPump.lockFromPlugin("the plugin's shot") end)
		elseif eventData == "Rifle" and okBolt and rifleBolt ~= nil and rifleBolt.lockFromPlugin ~= nil then
			pcall(function() rifleBolt.lockFromPlugin("the plugin's shot") end)
		end
	elseif eventName == "sh2vr_light" then
		-- 2026-12-04, b055: the flashlight taken in the left hand at the left shoulder (holsters.cpp), or put back.
		-- The pack's own "Light Location" does the work: 1 = Head, 2 = OffHand (the light on the off hand's
		-- controller, the flashlight's model on that hand). Sent on a change and once a second.
		local want = (eventData == "hand") and 2 or 1
		pcall(function()
			local configui = require("libs/configui")
			if configui.getValue("light_type") ~= want then
				configui.setValue("light_type", want)
				print("[sh2vr_bridge] the flashlight: Light Location set to " .. (want == 2 and "OffHand (in the left hand)" or "Head"))
			end
		end)
	elseif eventName == "sh2vr_cutover" then
		-- 2026-12-19, b116 (SH2-078): the plugin says a cutscene is over (James holds the view again) while the game's flag lingers
		SH2VR_CUT_OVER = (eventData == "1")
	elseif eventName == "sh2vr_face" then
		-- 2026-12-29, b216 (SH2-197): a cutscene on the flat screen is over: main.lua's own direction for James starts again from
		-- where the game leaves him ("0" = one began: nothing waits)
		SH2VR_FACE = (eventData == "1")
	elseif eventName == "sh2vr_fly" then
		-- 2026-12-22 (SH2-105, flyhold.cpp): Enhanced VR Presence's camera flies: main.lua keeps the head's turn as it was
		-- (no re-centre, the control rotation from the kept turn), so James and the view do not turn with the flown head
		SH2VR_FLY = (eventData == "1")
	elseif eventName == "sh2vr_move" then
		-- 2026-12-25, b197 (SH2-097, moveweapon.cpp): James vaults, squeezes, crawls or climbs in his own body: main.lua sends the
		-- weapon home to his own hand for it, and back to the VR arms after it
		SH2VR_MOVE = (eventData == "1")
		if SH2VR_ON_MOVE ~= nil then
			local ok, err = pcall(SH2VR_ON_MOVE, SH2VR_MOVE)
			if not ok then pcall(function() uevr.params.functions.dispatch_custom_event("sh2vr_say", "the weapon's change of hands failed: " .. tostring(err)) end) end
		end
	elseif eventName == "sh2vr_freeze" then
		-- 2026-12-20, b124 (SH2-081): the plugin holds the last gameplay frame as a frozen world before a cutscene; the pack
		-- treats it as a cutscene from that frame (the VR hands and arms go at once, Tefa's clip "cutscene start 1")
		SH2VR_FREEZE = (eventData == "1")
	elseif eventName == "sh2vr_turn" then
		-- 2026-12-22 (devturn.cpp, a dev helper for unattended runs on the real headset): turn the view to a world yaw.
		-- The input library owns the view's direction (decoupledYaw); switching it off forgets that direction, and it
		-- starts again from where James faces once it is back on.
		local yaw = tonumber(eventData)
		if yaw ~= nil then
			pcall(function()
				local input = require("libs/input")
				local pawn = uevr.api:get_local_pawn(0)
				if pawn == nil then return end
				input.setDisabled(true)
				local rot = uevrUtils.rotator(0, yaw, 0)
				pawn:K2_SetActorRotation(rot, false)
				if pawn.Controller ~= nil then pawn.Controller:SetControlRotation(rot) end
				if pawn.RootComponent ~= nil then pawn.RootComponent:K2_SetWorldRotation(rot, false, {}, false) end
				input.setDisabled(false)
				print("[sh2vr_bridge] the view turned to world yaw " .. tostring(yaw) .. " (a dev helper)")
			end)
		end
	elseif eventName == "sh2vr_newgun" then
		-- 2026-12-23 (SH2-107, newgun.cpp): data = the name of the plugin's gun in hand that the pack must leave alone,
		-- empty = none. Sent on a change and again every second (a script reset forgets it).
		local name = (eventData ~= nil and eventData ~= "") and eventData or nil
		if name ~= SH2VR_NEWGUN then
			print("[sh2vr_bridge] the plugin's own gun in hand: " .. tostring(name) .. " (the pack's shotgun pump and shells " .. (name ~= nil and "stand down" or "are back") .. ")")
		end
		SH2VR_NEWGUN = name
	elseif eventName == "sh2vr_ik_mesh" then
		if eventData ~= nil and eventData ~= "" then SH2VR_IK_MESH_NAME = eventData else SH2VR_IK_MESH_NAME = nil end
	end
end)
