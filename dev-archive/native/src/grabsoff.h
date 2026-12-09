// grabsoff.h -- ENEMY GRABS OFF (row SH2-043; Tefa 2026-12-05: "can we completely disable enemy grabs in this game,
// they are very janky in VR and if can be disabled somehow, would be far less work than fixing the actual being
// grabbed by the enemy"; 2026-12-09: ordinary enemies only, the bosses untouched).
//
// What the running game showed (2026-12-09, /lm, the connector; note 2026-12-09e):
//  - every enemy carries its attacks as objects under its attack part (`MaiAttackerComponent`); a grab on James is an
//    attack whose class is the game's `AISynchroAttack_C` or a child of it (the Lying Figure: 8 of its 34 attacks);
//    the ones that grab Maria have "Maria" in their class name and are left alone [verified-live, n=4 enemies];
//  - the game's decision tree asks each attack "is the target in your range" before it picks one, so a grab attack
//    whose range holds no distance is never picked and the enemy uses its other attacks [verified-live, n=2 lives];
//  - ONE scripted enemy opens with a grab that is not range-checked: it carries the tag
//    `ai.anim.Attack.FirstEncounter`; with the tag gone it behaves like any other [verified-live, n=2 lives];
//  - an enemy that had ALREADY picked a grab as its next attack waits on it for ever; forcing another attack once
//    (the attack part's own `ForceNextAttack`) frees it [verified-live, n=2].
// So, for the enemy kinds in settings.h (GRABS_OFF_ENEMIES), a few times a second:
//  1. each grab attack gets the range "nothing" through its own `SetAttackRange` (its old range kept);
//  2. the first-encounter tag is taken off the enemy;
//  3. an enemy whose next attack is a grab is handed the attack its own `FindBestAttack` names instead.
// Which step runs last (PROTOCOL 11): the game fills an enemy's attacks once, when it appears; nothing of the game's
// sets a range afterwards, so our write is the last one. Proof of effect is in the log: after each write the range is
// read back, and the grab recorder (firstperson.cpp, `grabwatch:`) says so if a grab happens anyway.
// A file sh2vr_grabs.txt in the profile gives the game's own grabs back (the old ranges restored) for an A/B.
// Not covered: bosses and any enemy kind not in the list (each named once in the log), finishers, grabs on Maria.
#pragma once

namespace sh2vr::grabsoff {

void tick(float delta);

} // namespace sh2vr::grabsoff
