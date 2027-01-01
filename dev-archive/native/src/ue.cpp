// ue.cpp -- see ue.h
#include "ue.h"

#include <unordered_map>

#include <chrono>
#include "modewatch.h"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace sh2vr::ue {

namespace {
std::set<std::wstring> g_refused;   // one log line per function, not one per frame

bool refuse(std::wstring_view fn, const char* why) {
    if (g_refused.insert(std::wstring(fn)).second) LOGW("%s call refused: %s: %s", TAG, narrow(fn).c_str(), why);
    return false;
}

// the parameter's class name ("IntProperty", "StructProperty" ...) and, for a struct, the struct's name
std::wstring class_of(API::FProperty* p) {
    auto* c = p->get_class();
    return c != nullptr ? c->get_name() : L"";
}
std::wstring struct_of(API::FProperty* p) {
    auto* s = ((API::FStructProperty*)p)->get_struct();
    return s != nullptr ? s->get_fname()->to_string() : L"";
}

// writes one argument at its parameter's offset; false when the kinds do not match
bool put(uint8_t* buf, API::FProperty* p, const Arg& a) {
    const std::wstring cls = class_of(p);
    uint8_t* at = buf + p->get_offset();
    if (cls == L"BoolProperty") {
        if (a.kind != Arg::BOOL) return false;
        const uint32_t mask = ((API::FBoolProperty*)p)->get_byte_mask();
        if (a.b) *at |= (uint8_t)(mask != 0 ? mask : 1);
        return true;
    }
    if (cls == L"IntProperty") { if (a.kind != Arg::INT) return false; std::memcpy(at, &a.i, 4); return true; }
    if (cls == L"ByteProperty" || cls == L"EnumProperty") { if (a.kind != Arg::INT) return false; *at = (uint8_t)a.i; return true; }
    if (cls == L"FloatProperty") {
        const float f = a.kind == Arg::FLOAT ? a.f : a.kind == Arg::DOUBLE ? (float)a.d : a.kind == Arg::INT ? (float)a.i : 0.0f;
        if (a.kind != Arg::FLOAT && a.kind != Arg::DOUBLE && a.kind != Arg::INT) return false;
        std::memcpy(at, &f, 4); return true;
    }
    if (cls == L"DoubleProperty") {
        const double d = a.kind == Arg::DOUBLE ? a.d : a.kind == Arg::FLOAT ? (double)a.f : a.kind == Arg::INT ? (double)a.i : 0.0;
        if (a.kind != Arg::FLOAT && a.kind != Arg::DOUBLE && a.kind != Arg::INT) return false;
        std::memcpy(at, &d, 8); return true;
    }
    if (cls == L"ObjectProperty" || cls == L"ClassProperty" || cls == L"InterfaceProperty") {
        if (a.kind != Arg::OBJECT) return false; std::memcpy(at, &a.o, sizeof a.o); return true;
    }
    if (cls == L"NameProperty") { if (a.kind != Arg::NAME) return false; std::memcpy(at, &a.name, sizeof a.name); return true; }
    if (cls == L"StructProperty") {
        const std::wstring s = struct_of(p);
        if (s == L"Vector" && a.kind == Arg::VEC3) { std::memcpy(at, &a.v, sizeof a.v); return true; }
        if (s == L"Rotator" && a.kind == Arg::ROT) { std::memcpy(at, &a.r, sizeof a.r); return true; }
        if (s == L"Transform" && a.kind == Arg::TRANSFORM) { std::memcpy(at, &a.t, sizeof a.t); return true; }
        if (s == L"LinearColor" && a.kind == Arg::COLOR) { std::memcpy(at, &a.c, sizeof a.c); return true; }
        if (s == L"SlateColor" && a.kind == Arg::COLOR) { std::memcpy(at, &a.c, sizeof a.c); return true; }   // the colour, then "use it as it is" = 0
        return false;
    }
    if (cls == L"ArrayProperty") {   // 2026-12-22: a list the game reads from our memory (ue.h Array)
        if (a.kind != Arg::ARRAY) return false;
        if (a.arr.count <= 0 || a.arr.data == nullptr) return true;   // empty: the zeroed block already is an empty array
        auto* inner = ((API::FArrayProperty*)p)->get_inner();
        if (inner == nullptr) return false;
        const std::wstring ic = class_of(inner);
        const bool fits = a.arr.elem == Array::INT ? ic == L"IntProperty"
                        : a.arr.elem == Array::VEC3 ? ic == L"StructProperty" && struct_of(inner) == L"Vector"
                        : a.arr.elem == Array::VEC2 ? ic == L"StructProperty" && struct_of(inner) == L"Vector2D"
                        : a.arr.elem == Array::TANGENT ? ic == L"StructProperty" && struct_of(inner) == L"ProcMeshTangent" && ((API::FStructProperty*)inner)->get_struct()->get_properties_size() == 32 : false;
        if (!fits) return false;
        struct Raw { const void* data; int32_t num, max; } raw{a.arr.data, a.arr.count, a.arr.count};   // TArray: pointer, count, room
        static_assert(sizeof(Raw) == 16);
        std::memcpy(at, &raw, sizeof raw);
        return true;
    }
    if (cls == L"StrProperty") {     // 2026-12-24: a text the game reads from our memory (ue.h Text)
        if (a.kind != Arg::TEXT || a.text.s == nullptr) return false;
        const int32_t n = (int32_t)a.text.s->size() + 1;               // the engine counts the closing zero
        struct Raw { const wchar_t* data; int32_t num, max; } raw{a.text.s->c_str(), n, n};
        static_assert(sizeof(Raw) == 16);
        std::memcpy(at, &raw, sizeof raw);
        return true;
    }
    return false;   // delegates: not needed yet; add when a module needs one
}

// the byte size the return value occupies, for the fit check
size_t size_of(API::FProperty* p) {
    const std::wstring cls = class_of(p);
    if (cls == L"BoolProperty" || cls == L"ByteProperty" || cls == L"EnumProperty") return 1;
    if (cls == L"IntProperty" || cls == L"FloatProperty") return 4;
    if (cls == L"DoubleProperty" || cls == L"ObjectProperty" || cls == L"ClassProperty" || cls == L"NameProperty") return 8;
    if (cls == L"StructProperty") {
        const std::wstring s = struct_of(p);
        if (s == L"Vector" || s == L"Rotator") return 24;
        if (s == L"Quat") return 32;
        if (s == L"Transform") return 96;
        if (s == L"QualifiedFrameTime") return 16;   // b119: FFrameTime (frame, sub-frame) + FFrameRate (cutscreen.cpp's sequence clock)
        if (s == L"FrameRate") return 8;
    }
    return 0;
}
} // namespace

bool call(API::UObject* obj, std::wstring_view fn, std::initializer_list<Arg> args, void* ret, size_t ret_size) {
    if (obj == nullptr) return false;
    auto* cls = obj->get_class();
    auto* f = cls != nullptr ? cls->find_function(fn) : nullptr;
    if (f == nullptr) return refuse(fn, "no such function on this object's class");
    const int32_t size = f->get_properties_size();
    std::vector<uint8_t> buf((size_t)std::max<int32_t>(size, 1), 0);

    API::FProperty* ret_prop = nullptr;
    struct OutSlot { API::FProperty* prop; void* out; };
    OutSlot outs[8]{};
    int n_out = 0;
    size_t i = 0;
    for (auto* fld = f->get_child_properties(); fld != nullptr; fld = fld->get_next()) {
        auto* p = (API::FProperty*)fld;
        if (!p->is_param()) continue;
        if (p->is_return_param()) { ret_prop = p; continue; }
        if (i >= args.size()) { ++i; continue; }   // a trailing parameter not given stays zero, as UEVR's Lua binding does
        const Arg& a = *(args.begin() + i);
        if (!put(buf.data(), p, a)) return refuse(fn, "an argument does not match its parameter");
        if (a.out != nullptr && n_out < 8) outs[n_out++] = {p, a.out};   // read back after the call, whatever the flags say
        ++i;
    }
    if (i < args.size()) return refuse(fn, "more arguments than parameters");
    if (ret != nullptr) {
        if (ret_prop == nullptr) return refuse(fn, "it returns nothing, a return value was asked for");
        if (size_of(ret_prop) != ret_size) return refuse(fn, "the return value is a different size than asked for");
    }
    obj->process_event(f, buf.data());
    for (int k = 0; k < n_out; ++k) std::memcpy(outs[k].out, buf.data() + outs[k].prop->get_offset(), size_of(outs[k].prop));
    if (ret != nullptr) {
        std::memcpy(ret, buf.data() + ret_prop->get_offset(), ret_size);
        if (class_of(ret_prop) == L"BoolProperty") {   // a bool return may be a bit in a byte
            const uint32_t mask = ((API::FBoolProperty*)ret_prop)->get_byte_mask();
            *(uint8_t*)ret = (*(uint8_t*)ret & (uint8_t)(mask != 0 ? mask : 1)) != 0 ? 1 : 0;
        }
    }
    return true;
}

std::string name_of(API::UObject* o) { return o != nullptr ? narrow(o->get_full_name()) : "null"; }

// 2026-12-04, b055: a class the game loads on demand (a menu's widget blueprint) is UNLOADED again when its last
// widget is gone and comes back at ANOTHER address the next time the menu opens. The address was kept for the whole
// run, so from the second opening on the pause menu was looked for under a dead class and never found: the button
// layer stayed on its PLAY rules inside it (Tefa: "the button layout kept changing from pressing X to go back ... to
// right thumb click"). Seen live on the simulator: "the pause menu is up" logged at the first pause of a run, nothing
// at the second while the menu stood on screen and the connector found its widget by the same class name.
//
// 2026-12-04, b056: b055's cure was worse than the fault. It looked such a class up by name again every 250 ms, and
// on EVERY call while it was unloaded; a lookup by name that FAILS walks every object the game has (about 85 ms with
// 185,000 objects), so from the moment the pause menu's class was unloaded each frame took 95 ms (seen live, the
// plugin's own cost line: "buttons 85.61"). Now:
//   - the game's own native classes (/Script/) never move: found once, kept;
//   - any other class: kept while the engine still knows the object at that address (a cheap check); when it does
//     not, or it was never found, it is looked up by name at most once every FIND_CLASS_AGAIN_MS, and a move is logged;
//   - a thing checked every frame must not hang on a class that comes and goes: the pause menu is now found through
//     its NATIVE parent class (settings.h PAUSE_WIDGET_CLASS), which never unloads.
API::UClass* find_class(std::wstring_view path) {
    struct Entry { API::UClass* c = nullptr; Held held; unsigned long long at = 0; int moves = 0; bool asked = false; };
    static std::map<std::wstring, Entry> cache;
    constexpr unsigned long long FIND_CLASS_AGAIN_MS = 3000;
    const std::wstring key(path);
    Entry& e = cache[key];
    const bool native = key.rfind(L"Class /Script/", 0) == 0;
    if (e.c != nullptr && (native || e.held.get() != nullptr)) return e.c;
    const unsigned long long now = GetTickCount64();
    if (e.asked && now - e.at < FIND_CLASS_AGAIN_MS) return nullptr;   // gone or never there: not asked again yet
    auto* c = API::get()->find_uobject<API::UClass>(path);
    if (e.c != nullptr && e.moves < 20) {
        ++e.moves;
        LOGI("%s ue: the class %s %s (it was at %p, now %p%s)", TAG, narrow(key).c_str(), c != nullptr ? "was unloaded and loaded again" : "is unloaded", (void*)e.c, (void*)c,
             alive((API::UObject*)e.c) ? "; ANOTHER thing stands at the old address" : "");
    }
    e.c = c; e.held.set((API::UObject*)c); e.at = now; e.asked = true;
    return c;
}

namespace {
// one step of load_class: a static function of KismetSystemLibrary with ONE input and a return value, both moved as bytes
struct Step { API::UFunction* f = nullptr; int32_t size = 0, in_off = 0, in_size = 0, ret_off = 0, ret_size = 0; };
bool step_of(API::UObject* lib, const wchar_t* fn, const wchar_t* in_cls, const wchar_t* ret_cls, Step& s) {
    auto* c = lib->get_class();
    s.f = c != nullptr ? c->find_function(fn) : nullptr;
    if (s.f == nullptr) return refuse(fn, "no such function (load_class)");
    s.size = s.f->get_properties_size();
    API::FProperty* in = nullptr; API::FProperty* ret = nullptr;
    int n_in = 0;
    for (auto* fld = s.f->get_child_properties(); fld != nullptr; fld = fld->get_next()) {
        auto* p = (API::FProperty*)fld;
        if (!p->is_param()) continue;
        if (p->is_return_param()) ret = p; else { in = p; ++n_in; }
    }
    if (in == nullptr || ret == nullptr || n_in != 1) return refuse(fn, "not one input and a return value (load_class)");
    if (class_of(in) != in_cls || class_of(ret) != ret_cls) return refuse(fn, "its input or return value is another kind than expected (load_class)");
    s.in_off = in->get_offset(); s.ret_off = ret->get_offset();
    s.in_size = (s.ret_off > s.in_off ? s.ret_off : s.size) - s.in_off;      // up to the next parameter (padding included)
    s.ret_size = (s.in_off > s.ret_off ? s.in_off : s.size) - s.ret_off;
    return s.in_size > 0 && s.ret_size > 0 ? true : refuse(fn, "a parameter of no size (load_class)");
}
} // namespace

API::UClass* load_class(std::wstring_view asset_path) {
    API::UObject* lib = cdo(L"Class /Script/Engine.KismetSystemLibrary");
    if (lib == nullptr) return nullptr;
    Step make, conv, load;
    if (!step_of(lib, L"MakeSoftClassPath", L"StrProperty", L"StructProperty", make)
        || !step_of(lib, L"Conv_SoftClassPathToSoftClassRef", L"StructProperty", L"SoftClassProperty", conv)
        || !step_of(lib, L"LoadClassAsset_Blocking", L"SoftClassProperty", L"ClassProperty", load)) return nullptr;
    if (make.in_size < 16 || load.ret_size < (int32_t)sizeof(void*)) { refuse(L"LoadClassAsset_Blocking", "parameter sizes not as expected (load_class)"); return nullptr; }
    const std::wstring path(asset_path);
    // 1. the text -> the engine's own class path (an FString the engine only reads: pointer, length with the end mark, room)
    std::vector<uint8_t> b1((size_t)make.size, 0), b2((size_t)conv.size, 0), b3((size_t)load.size, 0);
    struct Str { const wchar_t* data; int32_t num, max; } str{path.c_str(), (int32_t)path.size() + 1, (int32_t)path.size() + 1};
    static_assert(sizeof(Str) == 16);
    std::memcpy(b1.data() + make.in_off, &str, sizeof str);
    lib->process_event(make.f, b1.data());
    // 2. the class path -> a soft class reference
    std::memcpy(b2.data() + conv.in_off, b1.data() + make.ret_off, (size_t)std::min(make.ret_size, conv.in_size));
    lib->process_event(conv.f, b2.data());
    // 3. the reference, loaded now
    std::memcpy(b3.data() + load.in_off, b2.data() + conv.ret_off, (size_t)std::min(conv.ret_size, load.in_size));
    lib->process_event(load.f, b3.data());
    API::UClass* c = nullptr;
    std::memcpy(&c, b3.data() + load.ret_off, sizeof c);
    LOGI("%s ue: load_class %s: %s (path struct %d bytes, soft reference %d bytes)", TAG, narrow(path).c_str(), c != nullptr ? name_of((API::UObject*)c).c_str() : "NOT loaded", make.ret_size, conv.ret_size);
    return c;
}

bool set_number_text(API::UObject* text_block, int32_t n) {
    constexpr int32_t MIN_DIGITS = 1, MAX_DIGITS = 324;   // the function's own defaults (0 digits would print nothing)
    constexpr size_t KEEP_MAX = 2000;
    // the texts are the engine's shared objects: what Conv_IntToText hands back is never given up by us, so it is made once a
    // number and kept, instead of one left behind at every refresh
    static std::map<int32_t, std::vector<uint8_t>> made;
    if (text_block == nullptr) return false;
    auto it = made.find(n);
    if (it == made.end()) {
        if (made.size() >= KEEP_MAX) return refuse(L"Conv_IntToText", "too many different numbers");
        API::UObject* lib = cdo(L"Class /Script/Engine.KismetTextLibrary");
        auto* lc = lib != nullptr ? lib->get_class() : nullptr;
        auto* conv = lc != nullptr ? lc->find_function(L"Conv_IntToText") : nullptr;
        if (conv == nullptr) return refuse(L"Conv_IntToText", "no such function");
        const Arg args[] = {Arg(n), Arg(false), Arg(false), Arg(MIN_DIGITS), Arg(MAX_DIGITS)};   // value, always a sign, thousands marks, fewest digits, most
        const int32_t size = conv->get_properties_size();
        std::vector<uint8_t> buf((size_t)std::max<int32_t>(size, 1), 0);
        API::FProperty* ret = nullptr;
        size_t i = 0;
        for (auto* fld = conv->get_child_properties(); fld != nullptr; fld = fld->get_next()) {
            auto* p = (API::FProperty*)fld;
            if (!p->is_param()) continue;
            if (p->is_return_param()) { ret = p; continue; }
            if (i >= std::size(args) || !put(buf.data(), p, args[i])) return refuse(L"Conv_IntToText", "its parameters are not as expected");
            ++i;
        }
        if (i != std::size(args) || ret == nullptr || class_of(ret) != L"TextProperty" || size - ret->get_offset() < 16) return refuse(L"Conv_IntToText", "its parameters are not as expected");
        lib->process_event(conv, buf.data());
        it = made.emplace(n, std::vector<uint8_t>(buf.begin() + ret->get_offset(), buf.end())).first;
    }
    auto* bc = text_block->get_class();
    auto* set = bc != nullptr ? bc->find_function(L"SetText") : nullptr;
    if (set == nullptr) return refuse(L"SetText", "no such function on this object's class");
    API::FProperty* in = nullptr;
    int n_in = 0;
    for (auto* fld = set->get_child_properties(); fld != nullptr; fld = fld->get_next()) {
        auto* p = (API::FProperty*)fld;
        if (p->is_param()) { in = p; ++n_in; }
    }
    if (n_in != 1 || class_of(in) != L"TextProperty") return refuse(L"SetText", "not one text parameter");
    const int32_t room = set->get_properties_size() - in->get_offset();
    if (room < 16 || (size_t)room != it->second.size()) return refuse(L"SetText", "the text is a different size than Conv_IntToText's");
    std::vector<uint8_t> buf((size_t)set->get_properties_size(), 0);
    std::memcpy(buf.data() + in->get_offset(), it->second.data(), it->second.size());
    text_block->process_event(set, buf.data());
    return true;
}

API::UObject* cdo(std::wstring_view class_path) {
    auto* c = find_class(class_path);
    return c != nullptr ? c->get_class_default_object() : nullptr;
}

bool alive(API::UObject* o) { return o != nullptr && API::UObjectHook::exists(o); }
bool valid(API::UObject* o) {
    bool yes = true;
    return alive(o) && (!call_ret(cdo(L"Class /Script/Engine.KismetSystemLibrary"), L"IsValid", {o}, yes) || yes);
}
bool destroy_actor(API::UObject* o, const char* who) {
    if (!alive(o) || !modewatch::may_remove(o, who)) return false;
    call(o, L"K2_DestroyActor", {});
    return true;
}
void Held::set(API::UObject* x) {
    o = x; name = 0; number = 0;
    if (x != nullptr) { const API::FName* n = x->get_fname(); name = n->comparison_index; number = n->number; }
}
API::UObject* Held::get() const {
    if (!alive(o)) return nullptr;
    const API::FName* n = o->get_fname();
    return n->comparison_index == name && n->number == number ? o : nullptr;
}

API::FName name(std::wstring_view s) { return API::FName(s); }
std::wstring str(const API::FName& n) { return n.to_string(); }
bool is_none(const API::FName& n) { return n.comparison_index == 0 || n.to_string() == L"None"; }

namespace {
struct Levels { API::UObject** data; int32_t num; int32_t max; };   // a TArray's header
const Levels* levels() {
    API::UObject* engine = reinterpret_cast<API::UObject*>(API::get()->get_engine());
    auto** vp = prop<API::UObject*>(engine, L"GameViewport");
    if (vp == nullptr || *vp == nullptr) return nullptr;
    auto** world = prop<API::UObject*>(*vp, L"World");
    if (world == nullptr || *world == nullptr) return nullptr;
    return prop<Levels>(*world, L"Levels");
}
} // namespace

// how many parts of the world are loaded (the world's Levels list), or -1
API::IConsoleVariable* cvar(const wchar_t* fixed_name) {
    struct Kept { API::IConsoleVariable* v = nullptr; std::chrono::steady_clock::time_point again{}; };
    static std::unordered_map<const wchar_t*, Kept> kept;
    Kept& k = kept[fixed_name];
    if (k.v != nullptr) return k.v;
    const auto now = std::chrono::steady_clock::now();
    if (now < k.again) return nullptr;
    auto* cm = API::get()->get_console_manager();
    k.v = cm != nullptr ? cm->find_variable(fixed_name) : nullptr;
    k.again = now + std::chrono::seconds(20);
    return k.v;
}

int levels_now() {
    const Levels* l = levels();
    return l != nullptr ? l->num : -1;
}

// a level lies in its own world object, that one in the package, and the package's name is the map's path
bool level_in_world(const API::FName& package) {
    const Levels* l = levels();
    if (l == nullptr || l->data == nullptr) return false;
    for (int32_t i = 0; i < l->num; ++i) {
        API::UObject* o = l->data[i];
        if (!alive(o) || (o = o->get_outer()) == nullptr || (o = o->get_outer()) == nullptr) continue;
        const API::FName* n = o->get_fname();
        if (n->comparison_index == package.comparison_index && n->number == package.number) return true;
    }
    return false;
}

} // namespace sh2vr::ue
