// gunparts.cpp -- see gunparts.h
//
// The mesh half [compile-verified 2026-12-22; NOT run yet]: the engine's ProceduralMeshComponent takes a part as plain
// lists (places, triangles, normals, picture coordinates) through CreateMeshSection; ue.cpp's call hands the lists over
// from our own memory (ue.h Array). The game has the component (modding-notes/2026-12-22e, the class list).
// What the first live run must show: (1) the class is found and the call is not refused, (2) the faces show from the
// outside (if a part shows from the inside only, its line takes `flip`), (3) the paint: BasicShapeMaterial's colour
// value is assumed to be named "Color" [hypothesis]; if the parts stay as they come, the name is another.
#include "gunparts.h"

#include <windows.h>

#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>

#include "gunpicture.h"
#include "objmesh.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::gunparts {

namespace {
constexpr int ATTACH_KEEP_RELATIVE = 0;   // EAttachmentRule
constexpr const wchar_t* MESH_COMPONENT_CLASS = L"Class /Script/ProceduralMeshComponent.ProceduralMeshComponent";
constexpr const wchar_t* SHAPE_COMPONENT_CLASS = L"Class /Script/Engine.StaticMeshComponent";
constexpr const wchar_t* PAINT_MATERIAL = L"Material /Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial";
constexpr const wchar_t* PAINT_VALUE = L"Color";   // [hypothesis] the material's colour value

static_assert(sizeof(objmesh::V3) == sizeof(ue::Vec3) && sizeof(objmesh::V2) == sizeof(ue::Vec2));

// the paint's material, kept between builds; when it is not there it is asked for again at most every PAINT_ASK_AGAIN_MS
// (a lookup by name that FAILS walks every object the game has, about 85 ms: ue.cpp find_class)
constexpr unsigned long long PAINT_ASK_AGAIN_MS = 10000;
API::UObject* g_paint = nullptr;
unsigned long long g_paint_asked = 0;
API::UObject* paint_material() {
    if (ue::alive(g_paint)) return g_paint;
    const unsigned long long now = GetTickCount64();
    if (g_paint_asked != 0 && now - g_paint_asked < PAINT_ASK_AGAIN_MS) return nullptr;
    g_paint_asked = now;
    g_paint = API::get()->find_uobject<API::UObject>(PAINT_MATERIAL);
    if (g_paint == nullptr) LOGW("%s gunparts: the paint's material is not in memory (%ls): parts stay as they come", TAG, PAINT_MATERIAL);
    return g_paint;
}

// what one build looks up once
struct Assets {
    API::UObject* cube = nullptr; API::UObject* sphere = nullptr; API::UObject* cylinder = nullptr;
    bool asked_shapes = false;
    API::UObject* shape(const std::string& s) {
        if (!asked_shapes) {
            asked_shapes = true;
            cube = API::get()->find_uobject<API::UObject>(L"StaticMesh /Engine/BasicShapes/Cube.Cube");
            sphere = API::get()->find_uobject<API::UObject>(L"StaticMesh /Engine/BasicShapes/Sphere.Sphere");
            cylinder = API::get()->find_uobject<API::UObject>(L"StaticMesh /Engine/BasicShapes/Cylinder.Cylinder");
        }
        return s == "cube" ? cube : s == "sphere" ? sphere : cylinder;
    }
};

API::UObject* add_component(API::UObject* owner, const wchar_t* class_path) {
    auto* cls = ue::find_class(class_path);
    ue::Transform t;
    API::UObject* comp = nullptr;
    if (cls == nullptr || !ue::call_ret(owner, L"AddComponentByClass", {(API::UObject*)cls, true, t, false}, comp)) return nullptr;
    return comp;
}

// 2026-12-23: a mesh file read and understood once is kept, until the file's time, its scale or its flip changes
// (a pickup, an ammo box and every new build of a gun's look ask for the same few files)
struct Kept { FILETIME written{}; double scale = 1.0; bool flip = false; objmesh::Mesh mesh; std::vector<objmesh::Tangent> tan; };
std::map<std::wstring, Kept> g_kept;
const Kept* mesh_of(const std::wstring& path, double scale, bool flip) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a)) { LOGW("%s gunparts: no mesh file %s", TAG, narrow(path).c_str()); return nullptr; }
    if (auto it = g_kept.find(path); it != g_kept.end() && CompareFileTime(&it->second.written, &a.ftLastWriteTime) == 0 && it->second.scale == scale && it->second.flip == flip) return &it->second;
    std::ifstream f(path, std::ios::binary);
    if (!f) { LOGW("%s gunparts: no mesh file %s", TAG, narrow(path).c_str()); return nullptr; }
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    Kept k;
    std::string err;
    if (!objmesh::parse(text, k.mesh, err, scale, flip)) { LOGW("%s gunparts: %s: %s", TAG, narrow(path).c_str(), err.c_str()); return nullptr; }
    k.written = a.ftLastWriteTime; k.scale = scale; k.flip = flip;
    k.tan = objmesh::tangents(k.mesh);
    return &(g_kept[path] = std::move(k));
}

// a part from a mesh file; nullptr with one log line when the file or the engine says no
API::UObject* mesh_part(API::UObject* owner, const std::wstring& path, double scale, bool flip, int& triangles, bool& laid_out) {
    const Kept* kept = mesh_of(path, scale, flip);
    if (kept == nullptr) return nullptr;
    const objmesh::Mesh& m = kept->mesh;
    laid_out = !m.uv.empty();
    API::UObject* comp = add_component(owner, MESH_COMPONENT_CLASS);
    if (comp == nullptr) { LOGW("%s gunparts: the engine made no mesh component (is %ls in this game?)", TAG, MESH_COMPONENT_CLASS); return nullptr; }
    const int32_t n = (int32_t)m.pos.size();
    const ue::Array places{ue::Array::VEC3, m.pos.data(), n}, normals{ue::Array::VEC3, m.nrm.data(), n};
    const ue::Array uvs = m.uv.empty() ? ue::Array{} : ue::Array{ue::Array::VEC2, m.uv.data(), n};
    const ue::Array along = kept->tan.empty() ? ue::Array{} : ue::Array{ue::Array::TANGENT, kept->tan.data(), n};
    // CreateMeshSection(SectionIndex, Vertices, Triangles, Normals, UV0, VertexColors, Tangents, bCreateCollision)
    if (!ue::call(comp, L"CreateMeshSection", {(int32_t)0, places, ue::arr(m.tri), normals, uvs, ue::Array{}, along, false})) {
        ue::call(comp, L"K2_DestroyComponent", {comp});
        return nullptr;
    }
    int front = 0, back = 0;
    objmesh::facing(m, front, back);
    triangles += (int)m.tri.size() / 3;
    LOGI("%s gunparts: mesh %s: %d corner(s), %d triangle(s) (%d facing as their normals say, %d the other way), box %.1f %.1f %.1f .. %.1f %.1f %.1f cm%s", TAG,
         narrow(path.substr(path.find_last_of(L'\\') + 1)).c_str(), n, (int)m.tri.size() / 3, front, back, m.lo.x, m.lo.y, m.lo.z, m.hi.x, m.hi.y, m.hi.z, m.skipped > 0 ? " (some lines skipped)" : "");
    return comp;
}

void paint(API::UObject* comp, API::UObject* material, bool is_mesh, bool coloured, const ue::Color& c) {
    if (material == nullptr) return;
    if (is_mesh) ue::call(comp, L"SetMaterial", {(int32_t)0, material});   // a procedural mesh comes with the engine's grid picture
    if (!coloured) return;
    API::UObject* mid = nullptr;
    if (ue::call_ret(comp, L"CreateDynamicMaterialInstance", {(int32_t)0, material, ue::name(L"None")}, mid) && mid != nullptr)
        ue::call(mid, L"SetVectorParameterValue", {ue::name(PAINT_VALUE), c});
}
} // namespace

void build(API::UObject* owner, API::UObject* parent, const std::string& text, const std::wstring& folder, Built& out) {
    Assets assets;
    bool coloured = false;
    ue::Color colour;
    gunpicture::Wear wear;
    std::istringstream all(text);
    std::string line;
    while (std::getline(all, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream in(line);
        std::string kind;
        if (!(in >> kind) || kind[0] == '#') continue;
        if (kind == "set") { std::string k; double v = 0; if (in >> k >> v) out.sets[k] = v; else ++out.bad; continue; }
        if (kind == "colour" || kind == "color") {
            std::string first;
            in >> first;
            if (first == "off") { coloured = false; continue; }
            float g = 0, b = 0;
            if (in >> g >> b) { colour = {(float)std::atof(first.c_str()), g, b, 1.0f}; coloured = true; } else ++out.bad;
            continue;
        }
        if (kind == "picture" || kind == "bumps") {
            std::string file;
            if (!(in >> file)) { ++out.bad; continue; }
            (kind == "picture" ? wear.picture : wear.bumps) = file == "off" ? std::wstring() : folder + L"\\" + std::wstring(file.begin(), file.end());
            continue;
        }
        if (kind == "value") {
            std::string k; double v = 0;
            if (in >> k && k == "off") wear.values.clear(); else if (!k.empty() && in >> v) wear.values[k] = v; else ++out.bad;
            continue;
        }
        Part p;
        bool laid_out = false;
        if (const size_t colon = kind.find(':'); colon != std::string::npos) { p.name = kind.substr(colon + 1); kind.resize(colon); }
        std::string sock;
        if (!(in >> sock >> p.at.x >> p.at.y >> p.at.z >> p.rot.pitch >> p.rot.yaw >> p.rot.roll)) { ++out.bad; continue; }
        ue::Vec3 size{1, 1, 1};
        if (kind == "mesh") {
            std::string file, word;
            double scale = 1.0;
            bool flip = false;
            if (!(in >> file)) { ++out.bad; continue; }
            while (in >> word) { if (word == "flip") flip = true; else if (std::atof(word.c_str()) > 0.0) scale = std::atof(word.c_str()); }
            p.is_mesh = true;
            p.comp = mesh_part(owner, folder + L"\\" + std::wstring(file.begin(), file.end()), scale, flip, out.triangles, laid_out);
        } else if (kind == "cube" || kind == "sphere" || kind == "cylinder") {
            API::UObject* shape = assets.shape(kind);
            if (!(in >> size.x >> size.y >> size.z) || shape == nullptr) { ++out.bad; continue; }
            size = {size.x / 100.0, size.y / 100.0, size.z / 100.0};   // the shapes are 100 cm: the file's sizes are cm
            p.comp = add_component(owner, SHAPE_COMPONENT_CLASS);
            if (p.comp != nullptr) ue::call(p.comp, L"SetStaticMesh", {shape});
        } else { ++out.bad; continue; }
        if (p.comp == nullptr) { ++out.bad; continue; }
        ue::call(p.comp, L"SetCollisionEnabled", {(int32_t)0});
        const API::FName sn = sock == "-" ? ue::name(L"None") : ue::name(std::wstring(sock.begin(), sock.end()));
        ue::call(p.comp, L"K2_AttachToComponent", {parent, sn, ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, false});
        ue::call(p.comp, L"K2_SetRelativeLocationAndRotation", {p.at, p.rot, false});
        if (!p.is_mesh) ue::call(p.comp, L"SetRelativeScale3D", {size});
        const bool dressed = p.is_mesh && laid_out && wear.any() && gunpicture::wear(p.comp, parent, wear);
        if (p.is_mesh && wear.any() && !laid_out) LOGW("%s gunparts: a part has a picture but no picture layout (vt lines): it keeps its colour", TAG);
        if (dressed) ++out.pictured;
        else if (p.is_mesh || coloured) paint(p.comp, paint_material(), p.is_mesh, coloured, colour);
        ue::call(p.comp, L"SetVisibility", {true, false});
        out.parts.push_back(p);
    }
    // the drum rides on the crane: it swings out with it and turns about its own pivot
    Part* drum = out.find("drum");
    Part* crane = out.find("crane");
    if (drum != nullptr && crane != nullptr && drum->is_mesh && crane->rot.pitch == 0.0 && crane->rot.yaw == 0.0 && crane->rot.roll == 0.0) {
        ue::call(drum->comp, L"K2_AttachToComponent", {crane->comp, ue::name(L"None"), ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, false});
        drum->at = {drum->at.x - crane->at.x, drum->at.y - crane->at.y, drum->at.z - crane->at.z};
        drum->on_crane = true;
        ue::call(drum->comp, L"K2_SetRelativeLocationAndRotation", {drum->at, drum->rot, false});
    }
}

void destroy(Built& b) {
    for (auto& p : b.parts) if (ue::alive(p.comp)) ue::call(p.comp, L"K2_DestroyComponent", {p.comp});
    b = Built{};
}

} // namespace sh2vr::gunparts
