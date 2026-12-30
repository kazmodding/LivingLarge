// (0.73.87) The same question asked twice in one update. The mod asks the game about 150 things a frame, many of them the same (is she aiming, is
// she in a car, where is she), and nothing in the game moves on while our update runs. The first answer is kept until the update ends. Any call
// that isn't on one of these two lists drops every answer kept, so a question after a change is always asked again.
// Made from the SDK's names: a call added to the mod and not listed here only drops the answers.
namespace once {
// answers kept for the rest of the update: plain questions, no pointers in what they are asked
constexpr uint64_t kAsk[] = {
    0x3D4E6E6637D30DF7ull,  // GET_CLOCK_HOURS
    0x47DC2440B1E9DDCEull,  // GET_CLOCK_MINUTES
    0xD1F0E9882BD42914ull,  // DOES_ENTITY_EXIST
    0x6C660BB25792A0F9ull,  // GET_ENTITY_COORDS
    0xA44F6468DBED263Full,  // GET_ENTITY_FORWARD_VECTOR
    0x91D0AAF83DCF226Aull,  // GET_ENTITY_HEADING
    0x5ACC207E04945AEFull,  // GET_ENTITY_SPEED
    0xD225B15A307E896Eull,  // IS_ENTITY_A_PED
    0xACD84A9C13C36472ull,  // GET_CONTROL_NORMAL
    0x6A8DA5B50C5DE432ull,  // IS_CONTROL_PRESSED
    0x7736AFC7CCE82124ull,  // IS_PED_DEAD_OR_DYING
    0xA8DDB87144F9D4D4ull,  // IS_PED_GETTING_INTO_A_VEHICLE
    0xE2DA35F466854298ull,  // IS_PED_IN_ANY_VEHICLE
    0xE152AEA6B1DF64D3ull,  // IS_PED_IN_MELEE_COMBAT
    0x94C74948338D2A83ull,  // IS_PED_ON_ANY_BIKE
    0xA7E3A4AAB81B1688ull,  // IS_PED_RAGDOLL
    0x7D0DA88AD501AD08ull,  // IS_PED_RUNNING_MOBILE_PHONE_TASK
    0x7F07AEBCA854B5CFull,  // IS_PED_USING_ANY_SCENARIO
    0xB41E31626C906982ull,  // IS_PLAYER_FREE_AIMING
    0x6471F11FF69D8A77ull,  // PLAYER_PED_ID
    0x0742F4121381B7F0ull,  // IS_PED_RUNNING_TASK_ITEM_INTERACTION
    0xF5C1568E3496F097ull,  // IS_PED_ARMED
};
// calls that change none of those answers: the other questions, and what sets a rate, a shake, a sound, the sweat or the stamina
constexpr uint64_t kCalm[] = {
    0x9FEA8FB799F9C643ull,  // IS_PED_EXITING_TRANSPORT
    0x44F20B4EC549384Full,  // IS_ENTITY_PLAYING_ANIM_SCENE
    0xA05C61368D6F8DCAull,  // IS_ANY_SPEECH_PLAYING
    0xFC75A31343651E99ull,  // PLAY_PAIN
    0x897996699400483Dull,  // _GET_LAST_PLAYED_SPEECH_FOR_PED
    0x89B028FBEAC52BA8ull,  // DOES_CAM_EXIST
    0x13D4BE90ACAD1FDAull,  // GET_FINAL_RENDERED_CAM_COORD
    0xE1AF7095FB508868ull,  // GET_FINAL_RENDERED_CAM_FOV
    0xCE552407408387F8ull,  // IS_CINEMATIC_CAM_RENDERING
    0xB7CB1BED799F158Eull,  // IS_GAMEPLAY_CAM_RENDERING
    0x20D007B80AB8D37Full,  // IS_SCREEN_FADED_OUT
    0x005D10DBF313339Cull,  // IS_SCREEN_FADING_IN
    0x184772FFFD0C6410ull,  // IS_SCREEN_FADING_OUT
    0xAFADFAD6264CE4B9ull,  // SHAKE_GAMEPLAY_CAM
    0xED1BC94D87027417ull,  // VI_GET_CLOCK_EPOCH_SECONDS
    0x158C3F087DC97878ull,  // GET_ENTITY_HEALTH
    0x92E8F3C3EA28A89Full,  // GET_ENTITY_MAX_HEALTH
    0x3CD34B701F635079ull,  // GET_ENTITY_ROTATION
    0xC02617CEB5883C08ull,  // GET_ENTITY_SUBMERGED_LEVEL
    0xAE9F3C41A9C67419ull,  // GET_ENTITY_UPRIGHT_VALUE
    0xEEBC537984918413ull,  // HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY
    0xD2DC5E5303200848ull,  // HAS_ENTITY_CLEAR_LOS_TO_ENTITY
    0xB24B442EEC7E6F09ull,  // IS_ENTITY_A_MISSION_ENTITY
    0xA03313B33C26950Bull,  // IS_ENTITY_A_VEHICLE
    0xB68DFF497791C813ull,  // IS_ENTITY_IN_AIR
    0x53BB98DC221A3EDAull,  // IS_ENTITY_IN_WATER
    0x31DA83C1E4283C8Eull,  // IS_ENTITY_ON_FIRE
    0x3374F13934AF2850ull,  // GET_SCREEN_COORD_FROM_WORLD_COORD
    0xA89B909E4BE89767ull,  // GET_INTERIOR_FROM_ENTITY
    0x582C0998B0981713ull,  // GET_GAME_TIMER
    0x3ECFDDB46CE4A0B3ull,  // GET_RAIN_LEVEL
    0x13ADF63AA47B2F63ull,  // GET_CONTROL_UNBOUND_NORMAL
    0xECA72F2AB74C7793ull,  // SET_CONTROL_SHAKE
    0xED6802C6E75C1611ull,  // GET_MELEE_TARGET_FOR_PED
    0x17CDB10CB8FF5BE9ull,  // GET_PED_MAX_HEALTH
    0x8173B594DC070A03ull,  // GET_PED_NEARBY_PEDS
    0x05DEF27D30079634ull,  // GET_PED_NEARBY_VEHICLES
    0x27C85A0306D96E51ull,  // GET_VEHICLE_PED_IS_ENTERING
    0xE5D157829F6B52FEull,  // GET_VEHICLE_PED_IS_USING
    0x95CCFF1AC6674ED8ull,  // IS_PED_AIMING_FROM_COVER
    0xB74019DCAC1734B0ull,  // IS_PED_CLIMBING
    0xE4070D404D3F7933ull,  // IS_PED_DOING_DRIVEBY
    0x06D92CB2E2B94BE8ull,  // IS_PED_ENTERING_ANY_TRANSPORT
    0xF5ABA55C28E9B624ull,  // IS_PED_FACING_PED
    0xC7E07B7D44331FF4ull,  // IS_PED_FLEEING
    0xC81A652A609A243Aull,  // IS_PED_GOING_INTO_COVER
    0x566D8862467FF9E2ull,  // IS_PED_HUMAN
    0x9959D871B7A60E03ull,  // IS_PED_IN_COMBAT
    0xFF5F4068312543A6ull,  // IS_PED_JUMPING
    0x4C80A64DFE011982ull,  // IS_PED_ON_FOOT
    0x0667F0282335E6E2ull,  // IS_PED_PERFORMING_MELEE_ACTION
    0x739BA6AEDB4EFF39ull,  // IS_PED_RELOADING
    0x72CA8A3B6BECD283ull,  // IS_PED_RUNNING_MELEE_TASK
    0x32F80E5ECB9E97D7ull,  // IS_PED_SHOOTING
    0x124601077D955A79ull,  // IS_PED_SITTING_IN_ANY_VEHICLE
    0xED6A4B3D621CD89Cull,  // IS_PED_SWIMMING
    0x2F7A08BAFF18CB97ull,  // IS_PED_USING_ACTION_MODE
    0xA837DD93CB2953EEull,  // IS_PED_USING_SCENARIO_HASH
    0x0A8CF4A1EE838F2Eull,  // IS_PED_VAULTING
    0xBD882D146BFE0D2Dull,  // SET_PED_MAX_MOVE_BLEND_RATIO
    0xD7261ADD945BD73Aull,  // SET_PED_MAX_TIME_UNDERWATER
    0x5AF5C62EF7A407F0ull,  // SET_PED_MOVE_RATE_OVERRIDE
    0xA69C82E0D84FBFA0ull,  // SET_PED_SWEAT
    0x3F1794613C2B48ABull,  // _CHANGE_PED_STAMINA
    0xB965429790489BBDull,  // _GET_PED_DRUNKNESS
    0x49EC11AA34BD501Dull,  // _GET_PED_MAX_STAMINA
    0x76C5574A88A5E358ull,  // _GET_PED_STAMINA
    0x4972AD4AA69BCBDBull,  // _IS_PED_CLIMBING_LADDER
    0x10E774DDAF0EDB19ull,  // _IS_PED_DRUNK
    0x76405DE098A97F2Full,  // _RESTORE_PED_STAMINA
    0xA4FB052CBF9330AAull,  // _SET_PED_DRUNKNESS
    0x7A276DB410A5C2DDull,  // _SET_STAMINA_DEPLETION_MULTIPLIER
    0xC5754B5BCBA36066ull,  // _SET_STAMINA_RECHARGE_MULTIPLIER
    0xE14D40F7F7B2B95Dull,  // VI_GET_PERSCHAR_CHARACTER_HASH
    0x9351E011CE38F58Eull,  // _GET_PERSCHAR_PED_INDEX
    0x26A8372BB81C7A4Full,  // GET_PLAYER_INDEX
    0xF06CA07CB9FA3991ull,  // IS_PLAYER_TARGETTING_ANYTHING
    0x14308F2177663DBBull,  // SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER
    0x5CE1AA79C886F927ull,  // START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE
    0x6EC70A299A448D0Dull,  // HAS_NAMED_PTFX_ASSET_LOADED
    0xAD6886E212DF34E0ull,  // IS_PLAYER_SWITCH_IN_PROGRESS
    0x442FF77C7FBBDA3Bull,  // GET_ITEM_INTERACTION_ITEM_ID
    0x390A1492955C235Dull,  // GET_ITEM_INTERACTION_STATE
    0x357AEC127AE82B59ull,  // GET_PED_DESIRED_MOVE_BLEND_RATIO
    0x7D37D33C55ECA06Bull,  // IS_PED_ACTIVE_IN_SCENARIO
    0xFF376882F3C34D19ull,  // IS_PED_EXITING_SCENARIO
    0x0D0FF113D58B1E2Aull,  // IS_PED_GETTING_UP
    0xE890D75D3AD79003ull,  // IS_PED_RUNNING
    0xD3F03E97A81BA832ull,  // IS_PED_SPRINTING
    0x58EB2497FA5FEFF1ull,  // _GET_ITEM_INTERACTION_ENTITY_FROM_PED
    0xAA78625DD2FA8E44ull,  // _GET_SCENARIO_POINT_TYPE_PED_IS_USING
    0x8F49AC9944BF22DDull,  // GET_PED_IN_VEHICLE_SEAT
    0xD69AB11FF2A2EE6Aull,  // IS_VEHICLE_ON_ALL_WHEELS
    0x8B353295CA526C73ull,  // MODIFY_VEHICLE_TOP_SPEED
    0x465FE2ABC5781BB4ull,  // GET_CURRENT_PED_WEAPON
    0x6DEF2C9A2589560Cull,  // GET_ENTITY_MODEL
    0xAEF704E212175383ull,  // GET_SHAPE_TEST_RESULT
};
struct Kept { uint64_t id = 0, a[6] = {}, r[2] = {}; uint32_t n = 0, at = 0; };
Kept g_kept[512];
uint32_t g_at = 1;  // which answers count: moved on, all are dropped
bool g_open = false;
DWORD g_thread = 0;
std::atomic<uint64_t> g_saved{0};
struct Kind { uint64_t id = 0; uint8_t k = 0; };  // 1 kept, 2 calm
Kind g_kind[1024];
inline uint32_t slot(uint64_t id) { return uint32_t((id * 0x9E3779B97F4A7C15ull) >> 54); }
inline void learn(uint64_t id, uint8_t k) {
    uint32_t i = slot(id);
    while (g_kind[i].id && g_kind[i].id != id) i = (i + 1) & 1023;
    g_kind[i] = {id, k};
}
inline int kindOf(uint64_t id) {
    for (uint32_t i = slot(id); g_kind[i].id; i = (i + 1) & 1023) if (g_kind[i].id == id) return g_kind[i].k;
    return 0;
}
inline void open() {
    static const bool ready = [] { for (uint64_t id : kCalm) learn(id, 2); for (uint64_t id : kAsk) learn(id, 1); return true; }();
    if (++g_at == 0) { for (Kept& e : g_kept) e.at = 0; g_at = 1; }
    g_thread = GetCurrentThreadId(), g_open = ready;
}
inline void shut() { g_open = false; }
struct Call { uint64_t id = 0, a[64] = {}; uint32_t n = 0; };
inline Call& now() { static thread_local Call c; return c; }
// Where the answer is, or goes: null when nothing is to be kept.
inline Kept* place(const Call& c, bool& had) {
    had = false;
    if (c.n > 6) return nullptr;
    uint64_t h = c.id;
    for (uint32_t i = 0; i < c.n; ++i) h = (h ^ c.a[i]) * 0x9E3779B97F4A7C15ull, h ^= h >> 29;
    for (uint32_t k = 0; k < 8; ++k) {
        Kept& e = g_kept[(uint32_t(h) + k) & 511];
        if (e.at != g_at) return &e;
        if (e.id == c.id && e.n == c.n && memcmp(e.a, c.a, c.n * sizeof(uint64_t)) == 0) return had = true, &e;
    }
    return nullptr;
}
}  // namespace once
