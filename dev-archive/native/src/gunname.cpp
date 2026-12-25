// gunname.cpp -- see gunname.h
#include "gunname.h"

#include <cstring>

#include "settings.h"

namespace sh2vr::gunname {

namespace {
API::FName* place(API::UObject* weapon) { return reinterpret_cast<API::FName*>(reinterpret_cast<uint8_t*>(weapon) + settings::WEAPON_ROW_NAME_AT); }
bool answer(API::UObject* weapon, API::FName& name) { return ue::call_ret(weapon, L"GetItemDataRowName", {}, name); }
bool same(const API::FName& a, const API::FName& b) { return std::memcmp(&a, &b, sizeof a) == 0; }
} // namespace

bool lend(API::UObject* weapon) {
    if (!ue::alive(weapon)) return false;
    API::FName now{};
    const API::FName wanted = ue::name(LENT);
    if (!answer(weapon, now)) { LOGW("%s gunname: the weapon does not say its name: none lent, a dodge with it may crash", TAG); return false; }
    if (same(now, wanted)) return true;
    // the place is only written when it holds what the game's function just answered, and the answer must change with it
    if (!ue::is_none(now) || !same(*place(weapon), now)) { LOGW("%s gunname: the name is not where it was (it says '%s'): none lent, a dodge with it may crash", TAG, narrow(ue::str(now)).c_str()); return false; }
    *place(weapon) = wanted;
    API::FName after{};
    if (answer(weapon, after) && same(after, wanted)) return true;
    *place(weapon) = now;
    LOGW("%s gunname: written, but the weapon still says '%s': put back, a dodge with it may crash", TAG, narrow(ue::str(after)).c_str());
    return false;
}

void take_back(API::UObject* weapon) {
    API::FName now{};
    if (ue::alive(weapon) && answer(weapon, now) && same(now, ue::name(LENT)) && same(*place(weapon), now)) *place(weapon) = API::FName{};
}

} // namespace sh2vr::gunname
