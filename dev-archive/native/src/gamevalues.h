// gamevalues.h -- the MCP Game Bridge inside sh2vr (repo mcp-game-bridge-cubed, core/bridge.c copied unchanged into
// src/gamebridge/), and the values it offers (2026-12-22, row SH2-105). After Visceral RE8's gamevalues.cpp.
//
// The bridge answers on a named pipe, \\.\pipe\mcp-game-bridge-<the game's process id>. Enhanced VR Presence's Game
// tab lists what is registered here and steps the settable ones; the MCP server reads the same list.
//
// EVERY VALUE HERE IS A NUMBER IN A SWITCH FILE, never the mod's memory: "get" reads the file, "set" rewrites the
// file's one line (keyfile.h), and the part that owns the file takes the change at its next look (arms.cpp once a
// second). So nothing of the game is written from the pipe's thread, no owner changes, a set value outlives the
// game, and with no file every value reads as the mod's own default. Each sentence ends "[kept]": the game keeps it.
// Places are handed out in METRES (the files are in cm).
//   arms.*      sh2vr_arms.txt (arms.h): the shoulders under the headset, the stretch, the probe, the cuff, the elbow
//   holster.*   sh2vr_holsters.txt (holsterfile.h): each body spot's place from the head, and the reach
#pragma once

namespace sh2vr::gamevalues {

void start();   // once, at load, after evplink::start: registers the values and opens the pipe

} // namespace sh2vr::gamevalues
