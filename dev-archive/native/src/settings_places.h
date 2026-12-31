// settings_places.h -- the numbers and names of the placed things (places.cpp, places_enemy.cpp; SH2-149, SH2-185). 2026-12-29.
#pragma once

namespace sh2vr::settings {

constexpr const wchar_t* PLACES_LIST_FILE = L"sh2vr_places.txt";      // in the profile (wins, for trying out) or in its data folder (shipped)
constexpr const wchar_t* PLACES_CMD_FILE = L"sh2vr_placecmd.txt";     // one dev command per write: here | hand | status | reset | wake <id> | hit <id> <points>
constexpr float PLACES_FILE_CHECK_S = 1.0f;      // how often the two files are looked at
constexpr float PLACES_LEAVE_MAX_S = 1.0f;         // a gun taken by us lies on at most this long when the real one does not come
constexpr double PLACES_GUN_NEAR_CM = 300.0;      // a gun of ours this near James: the A press may be for it (quicktake.h)
constexpr unsigned char PLACES_ICON_LOOKED_AT = 2;  // the game's own mark on a pickup: near and looked at [verified-live 2026-12-29]
constexpr float PLACES_CHECK_S = 0.5f;           // how often the placing looks whether something is due
constexpr float PLACES_SETTLE_S = 3.0f;          // James in play this long, no load screen, no cutscene, before anything is made (the SH2-142 lesson: never in a camera cut's tick)
constexpr double PLACES_WITHIN_CM = 8000.0;      // a thing is made once James is this near its place (80 m: far out of sight indoors)
constexpr double PLACES_DRIFT_SAY_CM = 30.0;     // a sleeping figure found further than this from its place is said in the log (and put back)
constexpr int PLACES_LOG_MAX = 200;              // lines of this part in one run, the refusals not counted
constexpr int PLACES_MAKE_TRIES = 3;             // a thing that could not be made is tried this often, then left alone for the run
// what wakes a placed enemy (wakerule.h, places_wake.cpp): the numbers used when the list line gives none; the line's own rule
constexpr double PLACES_NEAR_CM = 150.0;         // near: James's head or a hand this near the other thing's place
constexpr double PLACES_CLOSE_CM = 100.0;        // close: its own attack radius, over the floor
constexpr double PLACES_LOOK_S = 2.5;            // look: this long in all
constexpr double PLACES_LOOK_DEG = 15.0;         // look: the middle of the view this near its chest counts
constexpr double PLACES_CLOSE_HEIGHT_CM = 200.0; // close: a head this much higher or lower is on another floor
constexpr double PLACES_CHEST_UP_CM = 30.0;      // its chest above its middle
constexpr double PLACES_HURT_MIN = 0.5;          // hurt: health lost, more than a rounding
constexpr float PLACES_WAKE_CHECK_S = 0.1f;      // how often the wake words are asked
constexpr float PLACES_WAKE_AFTER_S = 1.0f;      // nothing wakes it in its first second (it settles on its place)
constexpr float PLACES_WAKE_SAY_S = 5.0f;        // the count of `look` in the log at most this often, while it grows
// the game's own classes, by their package paths (read live 2026-12-29, modding-notes/2026-12-29c)
constexpr const wchar_t* PLACES_SPAWNER_ASSET = L"/Game/Game/AI/Characters/Monster/Monster_SP.Monster_SP_C";              // the game's general enemy spawner
constexpr const wchar_t* PLACES_MANNEQUIN_ASSET = L"/Game/Game/AI/Characters/Mannequin/Mannequin_CH.Mannequin_CH_C";      // the figure
constexpr const wchar_t* PLACES_MANNEQUIN_AI_ASSET = L"/Game/Game/AI/Characters/Mannequin/Mannequin_AI.Mannequin_AI_C";   // its controller
// the mark of a kill (places_mark.cpp, placemark.h): an empty pickup of the game's, far under the world, one spot for every id
constexpr double PLACES_MARK_Z = -50000.0;
constexpr double PLACES_MARK_STEP_CM = 100.0;
constexpr double PLACES_MARK_NEAR_CM = 20.0;
// the game's own pickup (places_item.cpp), read live 2026-12-29
constexpr const wchar_t* PLACES_ITEM_ASSET = L"/Game/Game/Gameplay/Interactions/Items/ItemBase_BP.ItemBase_BP_C";
constexpr const wchar_t* PLACES_ITEM_TABLE = L"DataTable /Game/Game/Gameplay/Data/Items/Items_DT.Items_DT";
constexpr const wchar_t* PLACES_MEDBOX_ASSET = L"/Game/Game/Gameplay/Interactions/Items/Containers/Instances/ItemsContainer_FirstAidKit_BP.ItemsContainer_FirstAidKit_BP_C";   // the med box (places_move.cpp)
constexpr double PLACES_MOVE_SAME_CM = 5.0;      // a thing of the game's this near the place its line names is that thing
constexpr double PLACES_REMOVE_NEAR_CM = 60.0;   // the med box to take out: a save made with b216 to b226 holds it 35 cm from the game's place
constexpr const wchar_t* PLACES_DRAWER_ASSET = L"/Game/Game/Gameplay/Interactions/InteractiveFurniture/Drawers/InteractiveDrawer_Base_ABP.InteractiveDrawer_Base_ABP_C";   // every drawer of the game is one
constexpr const wchar_t* PLACES_SLEEP_REASON = L"sh2vr-places";   // the reason handed to the controller's DisableBehaviorTree / EnableBehaviorTree

} // namespace sh2vr::settings
