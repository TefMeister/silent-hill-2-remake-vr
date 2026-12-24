// gunpicture.cpp -- see gunpicture.h
#include "gunpicture.h"

#include <windows.h>

#include <chrono>

#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::gunpicture {

namespace {
constexpr const wchar_t* LIBRARY = L"Class /Script/Engine.KismetRenderingLibrary";
constexpr const wchar_t* MATERIAL_PART = L"Handgun_02_A_MI";   // the game's pistol; its picture slots are the two below
constexpr const wchar_t* PICTURE_SLOT = L"Albedo0";
constexpr const wchar_t* BUMPS_SLOT = L"Normalmap0";

// a picture read once is used again while the engine still has it and its file is the same
struct Kept { FILETIME written{}; API::UObject* texture = nullptr; std::string name; };
std::map<std::wstring, Kept> g_kept;
struct Base { API::UObject* material = nullptr; std::string name; } g_base;

// the same object still, not another one that got its place in memory
bool same(API::UObject* o, const std::string& name) { return ue::alive(o) && ue::name_of(o) == name; }

std::string leaf(const std::wstring& path) { return narrow(path.substr(path.find_last_of(L'\\') + 1)); }

API::UObject* picture_of(const std::wstring& path, API::UObject* world) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a)) { LOGW("%s gunpicture: no picture file %s", TAG, narrow(path).c_str()); return nullptr; }
    if (auto it = g_kept.find(path); it != g_kept.end() && CompareFileTime(&it->second.written, &a.ftLastWriteTime) == 0 && same(it->second.texture, it->second.name)) return it->second.texture;
    const auto t0 = std::chrono::steady_clock::now();
    API::UObject* tex = nullptr;
    if (!ue::call_ret(ue::cdo(LIBRARY), L"ImportFileAsTexture2D", {world, ue::Text{&path}}, tex) || tex == nullptr) {
        LOGW("%s gunpicture: the engine could not read %s", TAG, leaf(path).c_str());
        return nullptr;
    }
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    int32_t w = 0, h = 0;
    ue::call_ret(tex, L"Blueprint_GetSizeX", {}, w);
    ue::call_ret(tex, L"Blueprint_GetSizeY", {}, h);
    LOGI("%s gunpicture: %s read in %.1f ms (%d x %d)", TAG, leaf(path).c_str(), ms, w, h);
    g_kept[path] = {a.ftLastWriteTime, tex, ue::name_of(tex)};
    return tex;
}

// the material that is copied: the one on the gun's own mesh, kept for the parts that hang on something else (a pickup)
API::UObject* base_of(API::UObject* parent) {
    API::UObject* m = nullptr;
    auto* cls = parent != nullptr ? parent->get_class() : nullptr;
    if (cls != nullptr && cls->find_function(L"GetMaterial") != nullptr && ue::call_ret(parent, L"GetMaterial", {(int32_t)0}, m) && m != nullptr
        && ue::name_of(m).find(narrow(MATERIAL_PART)) != std::string::npos) { g_base = {m, ue::name_of(m)}; return m; }
    return same(g_base.material, g_base.name) ? g_base.material : nullptr;
}

void put(API::UObject* copy, const wchar_t* slot, API::UObject* tex) {
    API::UObject* back = nullptr;
    ue::call(copy, L"SetTextureParameterValue", {ue::name(slot), tex});
    ue::call_ret(copy, L"K2_GetTextureParameterValue", {ue::name(slot)}, back);
    if (back != tex) LOGW("%s gunpicture: the slot %s did not take its picture", TAG, narrow(slot).c_str());
}
} // namespace

bool wear(API::UObject* comp, API::UObject* parent, const Wear& w) {
    API::UObject* base = base_of(parent);
    if (base == nullptr) { LOGW("%s gunpicture: the material %s is on nothing we know yet: a plain colour instead", TAG, narrow(MATERIAL_PART).c_str()); return false; }
    API::UObject* tex = picture_of(w.picture, comp);
    if (tex == nullptr) return false;
    API::UObject* copy = nullptr;
    if (!ue::call_ret(comp, L"CreateDynamicMaterialInstance", {(int32_t)0, base, ue::name(L"None")}, copy) || copy == nullptr) { LOGW("%s gunpicture: no changeable copy of the material", TAG); return false; }
    put(copy, PICTURE_SLOT, tex);
    if (!w.bumps.empty()) if (API::UObject* b = picture_of(w.bumps, comp)) put(copy, BUMPS_SLOT, b);
    for (const auto& [name, v] : w.values) ue::call(copy, L"SetScalarParameterValue", {ue::name(std::wstring(name.begin(), name.end())), (float)v});
    return true;
}

} // namespace sh2vr::gunpicture
