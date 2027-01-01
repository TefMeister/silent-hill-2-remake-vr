// meleesound_rule_test.cpp -- which melee sounds are refused (src/meleesound_rule.h; SH2-232). Run by tests/run.sh. No game.
// The names are the game's own, read from the running game on 2027-01-01.
#include <cstdio>

#include "../src/meleesound_rule.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    using namespace sh2vr::meleesound_rule;
    const char* atk = "AnimNotify_AkEvent_C /Game/Game/Characters/Humans/JamesSunderland/Animation/Combat/Melee/Attacks/Montages/Kuba_Pass/James_Atck_V1_Hit3.James_Atck_V1_Hit3.AnimNotify_AkEvent_C_1";
    const char* stomp = "AnimNotify_AkEvent_C /Game/Game/Characters/Humans/JamesSunderland/Animation/Combat/Melee/Attacks/Montages/James_GroundStomp_01_MONTAGE_v2.James_GroundStomp_01_MONTAGE_v2.AnimNotify_AkEvent_C_3";
    const char* hurt = "AnimNotify_AkEvent_C /Game/Game/Characters/Humans/JamesSunderland/Animation/Combat/Melee/HitReactions/James_HitReaction_Melee_0000_v1.James_HitReaction_Melee_0000_v1.AnimNotify_AkEvent_C_2";
    const char* dodge = "AnimNotify_AkEvent_C /Game/Game/Characters/Humans/JamesSunderland/Animation/Combat/Melee/Dodges/James_Melee_Dodge_Short_0000.James_Melee_Dodge_Short_0000.AnimNotify_AkEvent_C_0";
    const char* walk = "AnimNotify_AkEvent_C /Game/Game/Characters/Humans/JamesSunderland/Animation/Locomotion/James_Walk_Fwd.James_Walk_Fwd.AnimNotify_AkEvent_C_4";
    const char* enemy = "AnimNotify_AkEvent_C /Game/Game/Characters/Monsters/Mannequin/Animations/Attack/MQ__Run_Attack_250mm_02_V4.MQ__Run_Attack_250mm_02_V4.AnimNotify_AkEvent_C_0";
    const char* whoosh_ev = "AkAudioEvent /Game/WWiseAudio/Events/Characters/James/James_Weapons/Play_Wpn_Meele_Whooshes_Hard.Play_Wpn_Meele_Whooshes_Hard";
    const char* grunt = "AkAudioEvent /Game/WWiseAudio/Events/VO/NV/NV_James/Play_VO_Ja_NV_Grunt_SwingMiss_Short.Play_VO_Ja_NV_Grunt_SwingMiss_Short";
    const char* jacket = "AkAudioEvent /Game/WWiseAudio/Events/Characters/James/James_Movement/Foley/Jacket/Play_Chrc_James_Movement_Jacket_Dodges_Hard.Play_Chrc_James_Movement_Jacket_Dodges_Hard";
    const char* hurt_ev = "AkAudioEvent /Game/WWiseAudio/Events/VO/NV/NV_James/Play_VO_Ja_NV_Hurt.Play_VO_Ja_NV_Hurt";
    const char* step = "AkAudioEvent /Game/WWiseAudio/Events/Characters/James/James_Movement/Footsteps/Play_Chrc_James_Footstep.Play_Chrc_James_Footstep";
    check(refuse(atk, whoosh_ev, true), "the weapon's whoosh in an attack animation: refused");
    check(refuse(atk, whoosh_ev, false), "... also when the combat mode has not been seen yet (the first frames of a swing)");
    check(refuse(atk, grunt, true), "James's grunt at a swing: refused");
    check(refuse(atk, jacket, true), "his jacket's rustle in the swing: refused");
    check(refuse(stomp, "AkAudioEvent /Game/WWiseAudio/Events/VO/NV/NV_James/Play_VO_Ja_NV_Grunt_Hit_Heavy_Long.Play_VO_Ja_NV_Grunt_Hit_Heavy_Long", true), "the stomp's grunt: refused");
    check(!refuse(hurt, hurt_ev, true), "James hurt while he fights: heard");
    check(!refuse(dodge, "AkAudioEvent /Game/WWiseAudio/Events/VO/NV/NV_James/Play_VO_Ja_NV_Dodge.Play_VO_Ja_NV_Dodge", true), "a dodge is no attack: heard");
    check(!refuse(walk, step, true), "his steps: heard");
    check(!refuse(walk, step, false), "his steps outside a fight: heard");
    check(!refuse(enemy, "AkAudioEvent /Game/WWiseAudio/Events/Characters/Mannequin/Play_MQ_Attack_Whoosh.Play_MQ_Attack_Whoosh", true), "an enemy's own swing while James attacks: heard");
    check(refuse(walk, whoosh_ev, true), "James's weapon whoosh from any other animation while he attacks: refused (the rule of SH2-040)");
    check(!refuse(walk, whoosh_ev, false), "... and not when he is not attacking");
    check(!refuse("null", "(no event)", true), "a notify without a name: heard");
    std::printf("meleesound_rule: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
