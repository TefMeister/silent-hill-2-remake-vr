// meleesound_rule.h -- WHICH SOUNDS OF A MELEE ATTACK ARE REFUSED (SH2-232, SH2-040; 2027-01-01). Used by meleesound.cpp.
// Tefa, real headset, b240: "James must not make any melle attack sounds and the melee nail board or pipe must not make
// any swoohs sounds then attacking with it - only sounds when it hits anything, building or enemy or glass, then make
// the impact sound only."
// Read from the running game (b243, the connector: every AnimNotify_SHAkEvent of James's melee animations and its
// `Event`): the attack animations (.../JamesSunderland/Animation/Combat/Melee/Attacks/...) play only these by notify:
// the weapon's whoosh (Play_Wpn_Meele_Whooshes_Hard/Medium/Soft), James's voice (Play_VO_Ja_NV_Grunt_SwingMiss_Short,
// ..._Grunt_Hit_Heavy_Short/Long, ..._Charge_Heavy_Long) and the cloth of his jacket and jeans. No impact sound is
// among them: the hits come from the game's hit code, not from a notify. So every notify sound of a James attack
// animation is refused; outside them a swing word in the event's name while James attacks is refused as before.
// Pure text, no game: tests/meleesound_rule_test.cpp.
#pragma once

#include <cctype>
#include <string>

namespace sh2vr::meleesound_rule {

inline std::string lower(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }
inline bool has(const std::string& text, const char* word) { return text.find(word) != std::string::npos; }

// the notify belongs to one of James's own melee attack animations (its full name holds the animation's path)
inline bool james_attack_animation(const std::string& notify_full_name) {
    const std::string n = lower(notify_full_name);
    return has(n, "/jamessunderland/") && has(n, "/combat/melee/attacks/");
}

// the event is a swing's whoosh by its name
inline bool whoosh(const std::string& event_name) {
    const std::string n = lower(event_name);
    for (const char* w : {"whoosh", "woosh", "swoosh", "swish", "swing"}) if (has(n, w)) return true;
    return false;
}

// refused or not. in_attack: James is in a melee attack now or was a moment ago (the combat mode).
inline bool refuse(const std::string& notify_full_name, const std::string& event_name, bool in_attack) {
    if (james_attack_animation(notify_full_name)) return true;
    return in_attack && whoosh(event_name) && has(lower(event_name), "james");
}

} // namespace sh2vr::meleesound_rule
