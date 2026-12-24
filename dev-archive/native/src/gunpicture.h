// gunpicture.h -- a part of one of our guns wears its own picture file (2026-12-24, SH2-107; proven through the connector on
// 2026-12-23, note 2026-12-23f). The engine reads the PNG itself (KismetRenderingLibrary.ImportFileAsTexture2D), the part gets a
// changeable copy of the game's own pistol material, and the picture goes into that copy's slot, so the room lights it.
//
// The bumps: the engine reads every PNG as a colour picture (sRGB), which would bend a normal picture's numbers; so the file
// has to be written the other way round first (tools/gunpicture.py does it) and comes out right.
//
// How long a picture lives: the engine clears what nobody holds. The parts hold their material copies, the copies hold the
// pictures, and our guns are kept hidden when put away (newgun.cpp), so a picture is read once per level, at the level's start.
#pragma once

#include <map>
#include <string>

#include "common.h"

namespace sh2vr::gunpicture {

struct Wear {
    std::wstring picture, bumps;               // files (whole paths); empty = none
    std::map<std::string, double> values;      // the material's own numbers by name (`value <name> <number>`)
    bool any() const { return !picture.empty(); }
};

// comp (a mesh part, surface 0) wears it. `parent`: the gun's own mesh, whose material is copied (anything else: the pistol's
// material seen last). False with one log line when a step is missing: the caller paints the plain colour then.
bool wear(API::UObject* comp, API::UObject* parent, const Wear& w);

} // namespace sh2vr::gunpicture
