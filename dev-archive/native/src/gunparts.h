// gunparts.h -- a new gun's look, built from a text file of parts (2026-12-22, SH2-107 part 3; the shapes half moved
// here from newgun.cpp, the mesh half is new). One component per part, hung on a parent component in its own frame.
//
// The parts text, one line each (# = a comment):
//   <cylinder|cube|sphere>[:name] <socket or -> x y z  pitch yaw roll  sx sy sz        an engine basic shape (sizes in cm)
//   mesh[:name] <socket or -> x y z  pitch yaw roll  <file.obj> [scale] [flip]         a part from a mesh file
//   colour r g b      the parts after this line are painted (0..1 each);  colour off = as they come
//   picture <file.png>   the mesh parts after this line wear this picture (they need vt lines);  picture off = the colour again
//   bumps <file.png>     and this normal picture, made ready by tools/gunpicture.py;  bumps off     (gunpicture.h, SH2-107)
//   value <name> <number>  a number of the material's own by its name, for the parts after it;  value off = none
//   set <key> <number>                                                                 a number for whoever animates the parts
// x y z = the part's pivot in the parent's frame (cm), pitch yaw roll = its rest turn (degrees).
// A mesh file is looked for in the same folder as the parts text's own file (`folder`); it is an OBJ in the gun's own
// frame around the part's pivot (objmesh.h says exactly how). `flip` = its faces show from the inside only: turn them.
// A part named `drum` is hung on the part named `crane` when both exist (the crane must have no rest turn), so the
// drum swings out with the crane and turns about its own pivot.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "common.h"
#include "ue.h"

namespace sh2vr::gunparts {

struct Part {
    API::UObject* comp = nullptr;
    std::string name;
    ue::Vec3 at;            // the rest place it was given (relative to what it hangs on)
    ue::Rot rot;            // the rest turn
    bool is_mesh = false;   // from a file (false: an engine shape)
    bool on_crane = false;  // the drum, hung on the crane: `at` is relative to the crane
    bool off = false;       // switched off on purpose (newgun::show_part): the watch over the pieces leaves it alone
};

struct Built {
    std::vector<Part> parts;
    std::map<std::string, double> sets;   // the file's `set` lines
    int bad = 0;                          // lines not understood, or parts the engine did not make
    int triangles = 0;                    // of the mesh parts
    int pictured = 0;                     // parts that wear a picture of their own
    double get(const char* key, double fallback) const { auto it = sets.find(key); return it != sets.end() ? it->second : fallback; }
    Part* find(const char* name) { for (auto& p : parts) if (p.name == name) return &p; return nullptr; }
};

// Builds every part of `text` on `owner` (an actor), hung on `parent`. `folder`: where the mesh files are.
void build(API::UObject* owner, API::UObject* parent, const std::string& text, const std::wstring& folder, Built& out);
void destroy(Built& b);   // the components taken away again

} // namespace sh2vr::gunparts
