// ue.h -- calling the game's own functions by name from C++: `component:SetVisibility(true)` in the Lua pack is a
// UFunction call whose parameters UEVR's Lua binding filled in by reflection. This does the same for C++: find the
// function on the object's class, lay the arguments out by the function's own parameter offsets, call it, copy the
// return value back. Every ported module goes through here, so a wrong argument is refused with one log line
// instead of handed to the game (the lesson of the Village crash, 2026-10-22).
#pragma once

#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

#include "common.h"

namespace sh2vr::ue {

// Unreal 5 keeps these in doubles. Sizes checked below: a wrong size here would corrupt a parameter block.
struct Vec3 { double x = 0, y = 0, z = 0; };                 // FVector
struct Rot { double pitch = 0, yaw = 0, roll = 0; };         // FRotator
struct Quat { double x = 0, y = 0, z = 0, w = 1; };          // FQuat
struct alignas(16) Transform {                               // FTransform: rotation, translation, scale, 16-aligned
    Quat rot;
    Vec3 pos; double pad0 = 0;
    Vec3 scale{1, 1, 1}; double pad1 = 0;
};
static_assert(sizeof(Vec3) == 24 && sizeof(Rot) == 24 && sizeof(Quat) == 32 && sizeof(Transform) == 96);

struct Color { float r = 1, g = 1, b = 1, a = 1; };   // FLinearColor
struct Vec2 { double x = 0, y = 0; };                 // FVector2D
static_assert(sizeof(Vec2) == 16);

// 2026-12-22 (SH2-107 part 3): a TArray parameter the game only READS (const TArray<T>&): the game is handed our own
// memory for the length of the call (data, count, count), so the vector must outlive the call and the function must
// not keep or resize the array (CreateMeshSection copies it). The element kind is checked against the parameter's
// inner property; an EMPTY one fits any array parameter.
struct Array {
    enum Elem { EMPTY, VEC3, VEC2, INT, TANGENT } elem = EMPTY;   // TANGENT: FProcMeshTangent, 32 bytes (objmesh.h Tangent)
    const void* data = nullptr;
    int32_t count = 0;
};
inline Array arr(const std::vector<Vec3>& v) { return {Array::VEC3, v.data(), (int32_t)v.size()}; }
inline Array arr(const std::vector<Vec2>& v) { return {Array::VEC2, v.data(), (int32_t)v.size()}; }
inline Array arr(const std::vector<int32_t>& v) { return {Array::INT, v.data(), (int32_t)v.size()}; }

// 2026-12-24 (SH2-107): a text parameter the game only READS (const FString&), our own memory for the length of the call
struct Text { const std::wstring* s = nullptr; };

#pragma warning(push)
#pragma warning(disable : 4324)   // padded for Transform's 16-byte alignment: intended
struct Arg {
    enum Kind { BOOL, INT, FLOAT, DOUBLE, OBJECT, NAME, VEC3, ROT, TRANSFORM, COLOR, ARRAY, TEXT } kind;
    bool b = false; int32_t i = 0; float f = 0; double d = 0; API::UObject* o = nullptr; API::FName name;
    Vec3 v; Rot r; Transform t; Color c; Array arr; Text text;
    Arg(bool x) : kind(BOOL), b(x) {}
    Arg(int32_t x) : kind(INT), i(x) {}
    Arg(float x) : kind(FLOAT), f(x) {}
    Arg(double x) : kind(DOUBLE), d(x) {}
    Arg(API::UObject* x) : kind(OBJECT), o(x) {}
    Arg(API::FName x) : kind(NAME), name(x) {}
    Arg(Vec3 x) : kind(VEC3), v(x) {}
    Arg(Rot x) : kind(ROT), r(x) {}
    Arg(Transform x) : kind(TRANSFORM), t(x) {}
    Arg(Color x) : kind(COLOR), c(x) {}   // FLinearColor (2026-12-04, the ammo counter's brightness)
    Arg(Array x) : kind(ARRAY), arr(x) {}   // a list the game reads (2026-12-22, the mesh from a file)
    Arg(Text x) : kind(TEXT), text(x) {}   // a text the game reads (2026-12-24, a picture file's name)
    // an out-parameter: the game writes it and the value comes back into the caller's variable
    Arg(Vec3* x) : kind(VEC3), v(*x), out(x) {}
    Arg(Rot* x) : kind(ROT), r(*x), out(x) {}
    Arg(Transform* x) : kind(TRANSFORM), t(*x), out(x) {}
    Arg(float* x) : kind(FLOAT), f(*x), out(x) {}
    void* out = nullptr;
};
#pragma warning(pop)

// obj->fn(args...). False (with one log line per function) when the function is missing, an argument does not
// match its parameter, or the return value does not fit `ret_size`. `ret` receives the ReturnValue bytes.
bool call(API::UObject* obj, std::wstring_view fn, std::initializer_list<Arg> args, void* ret = nullptr, size_t ret_size = 0);
template <typename T>
bool call_ret(API::UObject* obj, std::wstring_view fn, std::initializer_list<Arg> args, T& out) {
    return call(obj, fn, args, &out, sizeof out);
}

std::string name_of(API::UObject* o);   // the object's full name in UTF-8, or "null"

API::UClass* find_class(std::wstring_view path);    // "Class /Script/Engine.Actor"; cached; nullptr if not loaded
// 2026-12-22 (SH2-107 part 3): a blueprint class that is NOT in memory, loaded from its package by the engine itself
// (KismetSystemLibrary: MakeSoftClassPath -> Conv_SoftClassPathToSoftClassRef -> LoadClassAsset_Blocking; the engine
// builds its own path structs, we only carry the bytes from one call to the next). `asset_path` without the kind word:
// "/Game/.../WeaponPistol_BP.WeaponPistol_BP_C". nullptr (one log line) when a step is missing or the load fails.
// A blocking load: a hitch of some milliseconds; nothing keeps the class alive but what is made from it.
API::UClass* load_class(std::wstring_view asset_path);
API::UObject* cdo(std::wstring_view class_path);    // a class's default object: where static functions are called
bool alive(API::UObject* o);                        // still a live object UEVR knows about (ANY object at that address: see Held)
bool valid(API::UObject* o);                        // alive, and the engine has not destroyed it (KismetSystemLibrary.IsValid, asked from outside)
bool destroy_actor(API::UObject* o, const char* who);   // 2026-12-31 (SH2-145): the ONE way our code removes an actor: alive, not a game mode / game state / player controller (modewatch.h refuses and says), then the game's own removal. `who` = the module, for the log
// An object kept over a death or a level change: its address alone is no proof, the game loads its things again and another object may
// have moved in there (F-599, 2026-12-25: the ammo counter's class). Kept with its name, a name of the engine's table never used twice
struct Held {
    API::UObject* o = nullptr;
    int32_t name = 0, number = 0;
    void set(API::UObject* x);
    API::UObject* get() const;                      // null once it is gone or another one stands there
};
// 2027-01-01 (SH2-204, F-796): a Held that reads and writes like the plain address it replaces, so a module's kept actor
// can never again be a stranger who moved into that address after a load: it reads as null once the object is gone OR
// another one stands there. was_set() = something was put in and never taken out (whether or not it still lives).
struct Kept {
    Held h;
    Kept& operator=(API::UObject* x) { h.set(alive(x) ? x : nullptr); return *this; }   // never the name of a dead one read
    operator API::UObject*() const { return h.get(); }
    API::UObject* get() const { return h.get(); }
    bool was_set() const { return h.o != nullptr; }
};
API::FName name(std::wstring_view s);               // an FName from text
std::wstring str(const API::FName& n);              // and back
bool is_none(const API::FName& n);                  // the "None" name GetParentBone returns past the root

// a TextBlock (UMG) shows this whole number: KismetTextLibrary.Conv_IntToText -> SetText, the engine's text carried as bytes
// from one call to the other (b178, the ammo counter). Each number's text is made once and kept for the run.
bool set_number_text(API::UObject* text_block, int32_t n);

// a property in place on an object, or nullptr (no write past a missing property)
template <typename T>
T* prop(API::UObject* o, std::wstring_view name) { return o != nullptr ? o->get_property_data<T>(name) : nullptr; }

bool level_in_world(const API::FName& package);   // this part of the world ("/Game/.../Lv_Name") is among the world's loaded ones (b232: never by a search through every object)
// 2027-01-01 (SH2-227): a console setting by its name, LOOKED UP ONCE and kept (a look-up by name costs about half a
// millisecond; a setting's object stays put for the run). `fixed_name` must be a fixed text (kept by its address). One
// not found is asked for again at most every 20 s. Game thread only.
API::IConsoleVariable* cvar(const wchar_t* fixed_name);
int levels_now();   // how many parts of the world are loaded (the world's Levels list), or -1 (2026-12-25, from lightfresh.cpp)

} // namespace sh2vr::ue
