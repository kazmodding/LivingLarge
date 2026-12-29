// Living Large: what the weight does to how the character moves (namespace fx), included into living_large.cpp.
//
// From Chubby 1 on, every stage adds a tenth of each effect, up to the whole of it at Max (the game's own four levels
// change nothing). Conditioning (lifestyle.inc, 0-100, built by training) eases the debuffs and adds to the buffs, Second
// Wind eases them for a while after a long effort. Each character has a difficulty and a strength of their own (Profiles).
// Only the character you play, and (Companion, off by default) the other one's walking pace.
//
// What the game lets us touch, and how (natives of build 1.0.2.1; "guide" names are unverified, see Kerosene's natives.h):
//   pace         SET_PED_MOVE_RATE_OVERRIDE, every frame: GTA VI moves a ped by its animation, so slower legs are a slower
//                ped (Kerosene's Run Speed found rates above 1.15 dropped; below 1 slows). Jumps, climbs, vaults,
//                ladders and getting into vehicles too, each its own rate; one that gains no height for 1.5 s goes on
//                at full speed (0.28.0 left Max stuck). Falls, ragdolls and getting up keep the game's speed
//   winded       SET_PED_MAX_MOVE_BLEND_RATIO 1.0 (walk), then 2.0 (no sprint) until breath is back. Set once as the
//                spell starts or changes; it holds until PED::_0x213B0A1D34B279B2 lets go, at the end (0.71.11, see holdTop)
//   tall walls   a climb that isn't a vault and lifts the ped past the stage's height: CLEAR_PED_TASKS
//   stamina      _SET_STAMINA_DEPLETION_MULTIPLIER / _RECHARGE_MULTIPLIER (guide)
//   breath       our own meter: sprinting, swimming, ladders, jumps and climbs fill it, rest empties it. Kept as one with
//                the game's stamina (_GET_PED_STAMINA / _CHANGE_PED_STAMINA, guide) once that reads sensibly; without it
//                the winded spell, sweat, camera and Second Wind still follow breath alone
//   camera       SHAKE_GAMEPLAY_CAM with JOLT_SHAKE, the only shake name Kerosene found to move the camera (and no
//                native sets its angle): small jolts in a steady rhythm, eased in and out, for a smooth sway
//   sweat        SET_PED_SWEAT, 0-100
//   falls        IS_ENTITY_IN_AIR and the height (IS_PED_FALLING reads false in 1.0.2.1): a hard landing takes health
//   health       SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER, and a share of each hit given back as resistance (max health
//                can't be raised: larp puts it back to 200 at once, seen in 0.28.1 and 0.28.2;
//                the game's defense modifiers are guide names with unknown types)
//   footing      SET_RAGDOLL_BLOCKING_FLAGS (GTA V's flags, as Kerosene's No Ragdoll uses them): bumps, objects, punches
//   heavy hits   the melee target's health drop while you fight it, made larger (as Kerosene's Super Punch finds hits)
//   bicycles     MODIFY_VEHICLE_TOP_SPEED (percent) on the bicycles named in effects.ini
//   underwater   SET_PED_MAX_TIME_UNDERWATER: the game's own value can't be read, so effects.ini gives it
//   body check   GET_PED_NEARBY_PEDS and APPLY_FORCE_TO_ENTITY in world directions (Kerosene's animal hits knock peds over so)
//   rest spots   PED::IS_PED_USING_ANY_SCENARIO / TASK::IS_PED_ACTIVE_IN_SCENARIO: sitting on a bench or chair
//   breath bar   (gone in 0.73.56: the game's stamina shows the mod's breath)
//   catch breath the game's "Exhausted" scenario (Kerosene's Animations list), TASK_START_SCENARIO_IN_PLACE_HASH
//   panting      AUDIO::PLAY_PAIN with the sound picked on the page (the game's voice lines have no known names)
//   heavy gait   PED::_FAKE_SET_PED_LOCO_INJURED (guide name; read in the 1.0.2.1 executable): a flag held every frame and
//                an amount 0-1, over 0.5 the game's stronger limp. Also while limping
//   food coma    eating seen by the eat scenarios (IS_PED_USING_SCENARIO_HASH) or Tools > Big Meal; _SET_PED_DRUNKNESS:
//                0-1, which the game rounds to five steps (sober, tipsy, slightly drunk, drunk, smashed); the walk follows
//                the step, so a low value shows on the screen and hardly in the walk
// Not possible with what the game exposes: jump height and noise for stealth. Vehicle entry and ladders are slowed with
// the same move rate; whether the game applies it to those animations is to be seen in game.

namespace life {  // lifestyle.inc
void drawMirror();  // (0.67.0) the Mirror Check box, every frame
float cond(int who);  // conditioning 0-100
float fullness(int who);
float fullLimit(int who);
float kgOf(int who);  // the scale, -1: not known
float stageNow(int who);  // (0.73.0) the stage with a fraction from the scale (within half a stage); without the scale the stage; -1: not known
bool weighs();
bool quiet();  // just loaded: the clock jumps
void effort(int who, float seconds, float burn, float metres, float sprintS, float swimS);
}

namespace fx {
#include "crouch.inc"  // (0.73.57) her stance, and what of ours may change it

// (0.73.59) Wanted. GET_PLAYER_WANTED_LEVEL takes the player's index, as in GTA V: the SDK lists an entity, and the mod gave it her
// ped, which names nobody, so every "not while wanted" here never held (Kerosene says the same: its builds table, engine_vicehook.cpp).
// Asked five times a second, by the index; the ped's answer is asked too, for the log only, the first few times the two differ.
int wantedNow(const Ped& me) {
    static double next = -1;
    static int lv = 0;
    if (g_now >= next || g_now < next - 1.0) {
        next = g_now + 0.2;
        const int by = vh::invoke<int>(0xF6740262543ACD06ull, PLAYER::GET_PLAYER_INDEX()), old = wantedNow(me);
        lv = by >= 0 && by <= 6 ? by : 0;
        static int told = 0, was = -1;
        if ((by != was || (old != by && told < 6)) && told < 30) ++told, was = by, logf("wanted: %d stars by the player's index; %d by her ped (the old way)", by, old);
    }
    return lv;
}
// (0.73.73) Try It for Heavy Gait (the user: "Needs testing. We have already worked on it, but didn't finish this part"): a limp
// without a fall, and the hurt look for a while, without being sore or winded
double g_limpAsk = -1, g_hurtLookUntil = -1;
bool g_handsView = false;  // (0.73.77) the phone or a first-person view: the arms, the back and the hips the game's, as with the gun (cfit::g_gunUp)
bool g_gunUp = false;  // (0.73.59) the gun is up, or was half a second ago (cfit::g_gunUp for the pose)

// ---- settings: effects.ini ----------------------------------------------------------------------------------------
struct Cfg {
    // debuffs, at Max (fractions; the file has percent)
    float walkSlow = 0.10f, sprintSlow = 0.30f;
    // animations, slower at Max (fractions): jumps, climbs, vaults, ladders, getting into vehicles
    float jumpAnim = 0.40f, climbAnim = 0.65f, vaultAnim = 0.60f, ladderAnim = 0.65f, enterAnim = 0.65f;
    float drain = 1.20f, recharge = 0.50f, heat = 0.50f;
    int heatFrom = 11, heatTo = 17;
    float sprintChubby = 60.f, sprintMax = 12.f, restChubby = 8.f, restMax = 20.f;
    int windedFrom = 8;
    float windedMin = 2.f, windedMax = 5.f, recoverTo = 40.f;
    float jumpCost = 6.f, climbCost = 15.f, ladderCost = 0.6f;
    int climbLimitFrom = 8;
    float climbHigh = 3.0f, climbMax = 1.8f;
    float fallSafeChubby = 5.f, fallSafeMax = 1.5f, fallDamage = 10.f, limpMax = 6.f;
    float swimSlow = 0.25f, underBase = 30.f, underLoss = 0.40f;
    float regenLoss = 0.50f;
    int camFrom = 6;
    float camBob = 0.035f, aimSway = 0.04f, dizzy = 0.06f, camEvery = 0.12f;
    float sweat = 1.f;
    float bikeSlow = 0.25f;
    std::string bikes = "bmx,cruiser,scorcher,tribike";
    float companionSlow = 0.30f;
    // buffs, at Max
    float resist = 0.30f, melee = 0.40f;
    int bumpsFrom = 4, objectsFrom = 8, punchesFrom = 10;
    // easing: conditioning (0-100) eases the debuffs by up to condEase and adds up to condBuff to the buffs
    float condEase = 0.40f, condBuff = 0.25f;
    float condPerPoint = 30.f, condDayCap = 6.f, condDecay = 3.f, condRestMin = 3.f;
    // body check, rest spots, heat strain, breath bar
    int bodyFrom = 8;
    float bodyShove = 4.f;  // the most speed (m/s) a body check gives (bodycheck.force went in 0.71.12: unused since 0.67.0)
    float restSit = 3.f;
    int strainFrom = 8;
    float strainAfter = 20.f, strainSecs = 4.f;
    // catching breath, panting, heavy gait, food coma
    // the game's scenarios for it: Exhausted, Ill (Stressed, to 0.30.8, only stands with arms crossed); on the ground: Ground Exhausted, Ground On Back Exhausted
    std::vector<uint32_t> catchStand{0xCFC20DF1u, 0xCEAEE720u}, catchGround{0xF27A5834u, 0xF96C7EA6u};
    float groundShare = 0.35f;
    int lieFrom = 11, catchFrom = kVanillaMax + 1;  // from Chubby 1 (0.30.5; before, only where running out means walking: High 1)
    float catchFinish = 30.f;  // seconds an idle may play on once breath is back

    float pantEvery = 2.2f;
    int gaitFrom = 8;
    float limpExtra = 4.f;  // the limp shows this much longer than the walk-only spell
    float comaChubby = 30.f, comaMax = 120.f, comaSlow = 0.30f, comaEat = 5.f;
    // metabolism (lifestyle.inc): the day's activity burn that cancels tonight's gain, and that takes off an added stage
    float burnCancel = 100.f, burnLose = 250.f;
    // difficulty: Casual, Realistic, Hardcore
    float diff[3] = {0.5f, 1.0f, 1.6f};
    float windAfter = 30.f, windFor = 60.f, windEase = 0.50f, windCooldown = 300.f;
};
Cfg g_cfg;
std::vector<uint64_t> g_bikeKeys;

std::string cfgPath() { return g_dir + "effects.ini"; }
#define HW_CFG_VERSION 11
#define HW_TEXT2(x) #x
#define HW_TEXT(x) HW_TEXT2(x)
constexpr int kCfgVersion = HW_CFG_VERSION;  // a file of an older version is kept as effects.ini.v<n>.bak and written anew
void writeDefaultCfg() {
    std::ofstream f(wpath(cfgPath()), std::ios::trunc);
    if (!f) return;
    f << "# Living Large effects: how the weight changes the way the character moves. Each number is the effect at Max;\n"
         "# from Chubby 1 on every stage adds a tenth of it (the game's own four levels change nothing). Switches: the\n"
         "# addon's Movement and Strength page. After a change by hand: Tools > Reload Settings Files. Delete this file for the defaults.\n"
         "# Stages, where a row takes one: 4 Chubby 1, 5 Chubby 2, 6 Chubby 3, 7 Chubby 4, 8 High 1 .. 12 High 5, 13 Max.\n"
         "version=" HW_TEXT(HW_CFG_VERSION) "\n"
         "\n# -- Movement --\n"
         "# Walking and running/sprinting this much slower, percent.\n"
         "move.walk_slow=10\nmove.sprint_slow=30\n"
         "# Animations this much slower at Max, percent: jumping, climbing, vaulting, ladders, getting into vehicles.\n"
         "# If a jump, climb or vault makes no headway for 1.5 s it goes on at full speed, so the character never gets stuck.\n"
         "anim.jump_slow=40\nanim.climb_slow=65\nanim.vault_slow=60\nanim.ladder_slow=65\nanim.enter_vehicle_slow=65\n"
         "\n# -- Stamina and breath --\n"
         "# The game's stamina: drains this much faster and refills this much slower, percent. Breath and the game's\n"
         "# stamina are one meter: whichever runs out first empties the other.\n"
         "stamina.drain_faster=120\nstamina.recharge_slower=50\n"
         "# Breath: seconds of sprinting until out of breath at Chubby 1 and at Max; seconds of rest to get it all back.\n"
         "breath.sprint_seconds_chubby=60\nbreath.sprint_seconds_max=12\nbreath.rest_seconds_chubby=8\nbreath.rest_seconds_max=20\n"
         "# Out of breath, from this stage on, you can only walk for a while: seconds at that stage and at Max.\n"
         "breath.winded_from=8\nbreath.winded_seconds_min=2\nbreath.winded_seconds_max=5\n"
         "# Once out of breath, no sprinting (running is fine) until breath is back under this much used, percent.\n"
         "breath.recover_to=40\n"
         "# Midday heat (hours, 24 h clock, from-to): breath and stamina go this much faster, percent.\n"
         "heat.extra=50\nheat.from_hour=11\nheat.to_hour=17\n"
         "\n# -- Climbing and falls --\n"
         "# Breath a jump and a climb or vault cost (percent of the meter); a ladder uses breath at this share of a sprint.\n"
         "climb.jump_cost=6\nclimb.climb_cost=15\nclimb.ladder=0.6\n"
         "# Tall walls: from this stage on, a climb that would lift the character higher than this (metres) is given up\n"
         "# (at that stage, and at Max). Vaults over fences and low ledges always work.\n"
         "climb.limit_from=8\nclimb.max_height_first=3.0\nclimb.max_height_max=1.8\n"
         "# Falls: the height (metres) a landing starts to hurt at Chubby 1 and at Max, health lost per metre above it,\n"
         "# and the most seconds of limping (walk only) after a hard landing, counted once the character walks.\n"
         "fall.safe_height_chubby=5\nfall.safe_height_max=1.5\nfall.damage_per_metre=10\nfall.limp_seconds_max=6\n"
         "\n# -- Swimming --\n"
         "# Swimming this much slower, percent. Breath underwater: the game's own seconds (it can't be read: set what you\n"
         "# see with the addon off) and how much shorter it gets, percent.\n"
         "swim.slow=25\nswim.underwater_seconds=30\nswim.underwater_shorter=40\n"
         "\n# -- Health --\n"
         "# Health refills this much slower, percent. Buff: this share of the damage of each hit is taken back, percent.\n"
         "# (The game puts max health back at once under larp, so there is no max health buff.)\n"
         "health.regen_slower=50\nhealth.resist=30\n"
         "\n# -- Camera --\n"
         "# Camera sway while running, sprinting and walking out of breath, from this stage on. It is made of small jolts\n"
         "# this many seconds apart that fade in and out; the strength of each for running, aiming after running, and\n"
         "# out of breath. Lower numbers are gentler.\n"
         "camera.from=6\ncamera.every=0.12\ncamera.step=0.035\ncamera.aim_sway=0.04\ncamera.dizzy=0.06\n"
         "\n# -- Sweat --\n"
         "# How much sweat shows after effort, percent of the most.\n"
         "sweat.amount=100\n"
         "\n# -- Bicycles --\n"
         "# Bicycles' top speed this much lower, percent, and which models are bicycles (Kerosene's model names).\n"
         "bike.slow=25\nbike.models=bmx,cruiser,scorcher,tribike\n"
         "\n# -- Buffs --\n"
         "# Melee hits this much harder, percent. Not knocked down, from this stage on: by bumps, by objects, by punches.\n"
         "melee.harder=40\nfooting.bumps_from=4\nfooting.objects_from=8\nfooting.punches_from=10\n"
         "\n# -- Conditioning (Lifestyle page) --\n"
         "# Fitness 0-100, built by sprinting, running, swimming, climbing and cycling, lost on idle days. At 100 the debuffs\n"
         "# are this much smaller and the buffs this much larger, percent (in proportion below).\n"
         "conditioning.eases=40\nconditioning.buffs=25\n"
         "# Seconds of effort for one point (a sprint second counts 1, running 0.5, swimming 0.8), most points a day, points\n"
         "# lost on a day with less than rest_minutes of effort.\n"
         "conditioning.seconds_per_point=30\nconditioning.most_a_day=6\nconditioning.idle_loss=3\nconditioning.rest_minutes=3\n"
         "\n# -- Metabolism (Lifestyle page) --\n"
         "# The day's activity burn (walking, running, sprinting, swimming, climbing, cycling; heavier stages burn more) that\n"
         "# cancels tonight's weight gain, and that takes off one added stage (above the game's High) at the end of the day.\n"
         "metabolism.cancel_gain=100\nmetabolism.lose_stage=250\n"
         "\n# -- Body check, rest, heat strain --\n"
         "# From this stage on, sprinting into people knocks them over. shove: the most speed it gives them, metres a second\n"
         "# (by how fast you run, never more than you run).\n"
         "bodycheck.from=8\nbodycheck.shove=4\n"
         "# Sitting on a bench or chair: breath comes back this many times faster, and sweat dries faster.\n"
         "rest.sitting=3\n"
         "# Heat strain: from this stage on, this many seconds of running in the midday heat bring a dizzy spell (walk only)\n"
         "# of this many seconds.\n"
         "heat.strain_from=8\nheat.strain_after=20\nheat.strain_seconds=4\n"
         "\n# -- Catching breath, panting, heavy gait, food coma --\n"
         "# Out of breath and standing still: the character catches breath in one of these scenarios, picked at random and never\n"
         "# the same twice in a row, from stage catch.from on (hashes; Kerosene's Animations list has others). catch.ground: on the ground, this share of the\n"
         "# times, percent, while there is a long rest ahead (Steps, Rest and Aches > Ground Rests); the last of them, lying down, from this stage on.\n"
         "catch.from=4\ncatch.scenarios=CFC20DF1,CEAEE720\ncatch.ground=F27A5834,F96C7EA6\ncatch.ground_share=35\ncatch.lie_from=11\n"
         "# Once breath is back the idle plays to its own end; one that goes on for longer than this many seconds is ended.\n"
         "catch.finish_seconds=30\n"
         "# Panting: a breath sound about every this many seconds while out of breath (the sound: Steps, Rest and Aches > Panting Sound).\n"
         "voice.pant_every=2.2\n"
         "# Heavy gait: the game's hurt walk while sore, out of breath or too hot, from this stage on (how strong: Body in Motion >\n# Constant Hurt Look). After a hard\n"
         "# landing the limp shows this many seconds longer than the walk-only spell.\n"
         "gait.from=8\ngait.limp_extra=4\n"
         "# Food coma after a big meal: seconds at Chubby 1 and at Max, how much slower, percent, and the seconds of eating it\n"
         "# takes (the stagger: Food > Food Coma Stagger).\n"
         "coma.seconds_chubby=30\ncoma.seconds_max=120\ncoma.slow=30\ncoma.eat_seconds=5\n"
         "\n# -- Difficulty (Profiles) --\n"
         "# All effects times this, percent, for Casual, Realistic and Hardcore.\n"
         "difficulty.casual=50\ndifficulty.realistic=100\ndifficulty.hardcore=160\n"
         "\n# -- Easing --\n"
         "# Second Wind: after this many seconds of sprinting or swimming in a short time, debuffs this much smaller,\n"
         "# percent, for this many seconds; then not again for this many seconds.\n"
         "ease.second_wind_after=30\nease.second_wind_percent=50\nease.second_wind_seconds=60\nease.second_wind_cooldown=300\n"
         "\n# -- Companion --\n"
         "# The other character, when around: walks and runs this much slower at Max, percent.\n"
         "companion.slow=30\n";
}

void loadCfg() {
    bool ok = false;
    auto kv = readIni(cfgPath(), &ok);
    const int version = ok && kv.count("version") ? atoi(kv["version"].c_str()) : 1;
    if (ok && version < kCfgVersion) {  // new rows and defaults: the old file is kept beside it
        const std::string bak = cfgPath() + ".v" + std::to_string(version) + ".bak";
        MoveFileExW(wpath(cfgPath()).c_str(), wpath(bak).c_str(), MOVEFILE_REPLACE_EXISTING);
        logf("effects: effects.ini of version %d kept as %s; new defaults written", version, bak.c_str());
        ok = false;
    }
    if (!ok) {
        writeDefaultCfg();
        kv = readIni(cfgPath(), &ok);
    }
    Cfg c;
    auto num = [&](const char* k, float def, float lo, float hi) {
        auto it = kv.find(k);
        if (it == kv.end()) return def;
        char* end = nullptr;
        const float v = strtof(it->second.c_str(), &end);
        return end == it->second.c_str() || !std::isfinite(v) ? def : std::min(hi, std::max(lo, v));
    };
    auto pct = [&](const char* k, float def, float hi) { return num(k, def * 100.f, 0.f, hi) / 100.f; };
    auto stage = [&](const char* k, int def) { return int(num(k, float(def), 4.f, float(kStages))); };
    c.walkSlow = pct("move.walk_slow", c.walkSlow, 60.f);
    c.sprintSlow = pct("move.sprint_slow", c.sprintSlow, 60.f);
    c.jumpAnim = pct("anim.jump_slow", c.jumpAnim, 75.f);
    c.climbAnim = pct("anim.climb_slow", c.climbAnim, 75.f);
    c.vaultAnim = pct("anim.vault_slow", c.vaultAnim, 75.f);
    c.ladderAnim = pct("anim.ladder_slow", c.ladderAnim, 75.f);
    c.enterAnim = pct("anim.enter_vehicle_slow", c.enterAnim, 75.f);
    c.drain = pct("stamina.drain_faster", c.drain, 500.f);
    c.recharge = pct("stamina.recharge_slower", c.recharge, 90.f);
    c.sprintChubby = num("breath.sprint_seconds_chubby", c.sprintChubby, 3.f, 600.f);
    c.sprintMax = num("breath.sprint_seconds_max", c.sprintMax, 3.f, 600.f);
    c.restChubby = num("breath.rest_seconds_chubby", c.restChubby, 1.f, 120.f);
    c.restMax = num("breath.rest_seconds_max", c.restMax, 1.f, 120.f);
    c.windedFrom = stage("breath.winded_from", c.windedFrom);
    c.windedMin = num("breath.winded_seconds_min", c.windedMin, 0.f, 30.f);
    c.windedMax = num("breath.winded_seconds_max", c.windedMax, 0.f, 30.f);
    c.recoverTo = num("breath.recover_to", c.recoverTo, 0.f, 95.f);
    c.heat = pct("heat.extra", c.heat, 300.f);
    c.heatFrom = int(num("heat.from_hour", float(c.heatFrom), 0.f, 23.f));
    c.heatTo = int(num("heat.to_hour", float(c.heatTo), 0.f, 24.f));
    c.jumpCost = num("climb.jump_cost", c.jumpCost, 0.f, 100.f);
    c.climbCost = num("climb.climb_cost", c.climbCost, 0.f, 100.f);
    c.ladderCost = num("climb.ladder", c.ladderCost, 0.f, 3.f);
    c.climbLimitFrom = stage("climb.limit_from", c.climbLimitFrom);
    c.climbHigh = num("climb.max_height_first", c.climbHigh, 0.8f, 20.f);
    c.climbMax = num("climb.max_height_max", c.climbMax, 0.8f, 20.f);
    c.fallSafeChubby = num("fall.safe_height_chubby", c.fallSafeChubby, 1.f, 50.f);
    c.fallSafeMax = num("fall.safe_height_max", c.fallSafeMax, 1.f, 50.f);
    c.fallDamage = num("fall.damage_per_metre", c.fallDamage, 0.f, 100.f);
    c.limpMax = num("fall.limp_seconds_max", c.limpMax, 0.f, 15.f);
    c.swimSlow = pct("swim.slow", c.swimSlow, 60.f);
    c.underBase = num("swim.underwater_seconds", c.underBase, 5.f, 600.f);
    c.underLoss = pct("swim.underwater_shorter", c.underLoss, 90.f);
    c.regenLoss = pct("health.regen_slower", c.regenLoss, 100.f);
    c.resist = pct("health.resist", c.resist, 60.f);
    c.camFrom = stage("camera.from", c.camFrom);
    c.camEvery = num("camera.every", c.camEvery, 0.05f, 1.f);
    c.camBob = num("camera.step", c.camBob, 0.f, 2.f);
    c.aimSway = num("camera.aim_sway", c.aimSway, 0.f, 2.f);
    c.dizzy = num("camera.dizzy", c.dizzy, 0.f, 2.f);
    c.sweat = pct("sweat.amount", c.sweat, 100.f);
    c.bikeSlow = pct("bike.slow", c.bikeSlow, 80.f);
    if (kv.count("bike.models")) c.bikes = kv["bike.models"];
    c.melee = pct("melee.harder", c.melee, 300.f);
    c.bumpsFrom = stage("footing.bumps_from", c.bumpsFrom);
    c.objectsFrom = stage("footing.objects_from", c.objectsFrom);
    c.punchesFrom = stage("footing.punches_from", c.punchesFrom);
    c.condEase = pct("conditioning.eases", c.condEase, 90.f);
    c.condBuff = pct("conditioning.buffs", c.condBuff, 200.f);
    c.condPerPoint = num("conditioning.seconds_per_point", c.condPerPoint, 1.f, 3600.f);
    c.condDayCap = num("conditioning.most_a_day", c.condDayCap, 0.f, 100.f);
    c.condDecay = num("conditioning.idle_loss", c.condDecay, 0.f, 100.f);
    c.condRestMin = num("conditioning.rest_minutes", c.condRestMin, 0.f, 600.f);
    c.burnCancel = num("metabolism.cancel_gain", c.burnCancel, 1.f, 100000.f);
    c.burnLose = num("metabolism.lose_stage", c.burnLose, 1.f, 100000.f);
    c.bodyFrom = stage("bodycheck.from", c.bodyFrom);
    c.bodyShove = num("bodycheck.shove", c.bodyShove, 0.f, 8.f);
    c.restSit = num("rest.sitting", c.restSit, 1.f, 20.f);
    c.strainFrom = stage("heat.strain_from", c.strainFrom);
    c.strainAfter = num("heat.strain_after", c.strainAfter, 3.f, 600.f);
    c.strainSecs = num("heat.strain_seconds", c.strainSecs, 0.f, 30.f);
    auto hashes = [&](const char* key, std::vector<uint32_t>& to) {
        if (!kv.count(key)) return;
        std::vector<uint32_t> v;
        const std::string text = kv[key];
        for (const char* p = text.c_str(); *p;) {
            char* end = nullptr;
            const uint32_t h = uint32_t(strtoul(p, &end, 16));
            if (end == p) { ++p; continue; }
            if (h) v.push_back(h);
            p = end;
        }
        to = v;
    };
    hashes("catch.scenarios", c.catchStand), hashes("catch.ground", c.catchGround);
    c.groundShare = pct("catch.ground_share", c.groundShare, 100.f);
    c.catchFinish = num("catch.finish_seconds", c.catchFinish, 0.f, 600.f);
    c.catchFrom = stage("catch.from", c.catchFrom);
    c.lieFrom = int(num("catch.lie_from", float(c.lieFrom), 1.f, 99.f));

    c.pantEvery = num("voice.pant_every", c.pantEvery, 0.5f, 30.f);
    c.gaitFrom = stage("gait.from", c.gaitFrom);
    c.limpExtra = num("gait.limp_extra", c.limpExtra, 0.f, 60.f);
    c.comaChubby = num("coma.seconds_chubby", c.comaChubby, 0.f, 1800.f);
    c.comaMax = num("coma.seconds_max", c.comaMax, 0.f, 1800.f);
    c.comaSlow = pct("coma.slow", c.comaSlow, 60.f);
    c.comaEat = num("coma.eat_seconds", c.comaEat, 0.f, 120.f);
    c.diff[0] = pct("difficulty.casual", c.diff[0], 300.f);
    c.diff[1] = pct("difficulty.realistic", c.diff[1], 300.f);
    c.diff[2] = pct("difficulty.hardcore", c.diff[2], 300.f);
    c.windAfter = num("ease.second_wind_after", c.windAfter, 5.f, 600.f);
    c.windEase = pct("ease.second_wind_percent", c.windEase, 100.f);
    c.windFor = num("ease.second_wind_seconds", c.windFor, 1.f, 600.f);
    c.windCooldown = num("ease.second_wind_cooldown", c.windCooldown, 0.f, 3600.f);
    c.companionSlow = pct("companion.slow", c.companionSlow, 60.f);
    g_cfg = c;
    g_bikeKeys.clear();
    std::stringstream ss(c.bikes);
    std::string name;
    while (std::getline(ss, name, ',')) {
        name.erase(0, name.find_first_not_of(" \t"));
        name.erase(name.find_last_not_of(" \t") + 1);
        const uint64_t k = name.empty() || !g_api || !KEROSENE_API_HAS(g_api, model_key) ? 0 : g_api->model_key(C(), name.c_str());  // (Kerosene 0.12.1)
        if (k) g_bikeKeys.push_back(k);
    }
    logf("effects: settings read (%d bicycle models)", int(g_bikeKeys.size()));
}

// ---- switches (the Effects page) -------------------------------------------------------------------------------------
// (BAR: the breath bar's, gone in 0.73.56; kept so the others keep their numbers)
enum Group { MOVE, STAMINA, CLIMB, SWIM, HEALTH, CAMERA, SWEAT, BIKES, HEAT, FOOTING, MELEE, WIND, COMPANION, NOTICES, BODYCHECK, STRAIN, REST, BAR,
             CATCH, GAIT, COMA, GROUND, GROUPS };
bool g_on = true;
bool g_tallOut = true;  // (0.71.14) Tall Walls Out of Reach: climbs past the stage's height are given up (off: every climb the game allows)
bool g_group[GROUPS] = {true, true, true, true, true, true, true, true, true, true, true, true, false, true, true, true, true, true, true, true, true, true};
int g_pant = 0;                                          // the panting sound (PLAY_PAIN's type), 0 none
int g_breathing = 200, g_chestAir = 100, g_waddle = 100, g_posture = 100, g_ripple = 100, g_dip = 100;
float g_dipDelay = 1.5f;  // seconds from standing at the vehicle, getting in, to the dip (0.32.0; 0.31.2 counted from the order)  // percent (0.31.0): the moving body
int g_limp = 100;                                        // percent: the limp after a hard landing (its lean and uneven steps)
int g_gait = 0, g_stagger = 35;                          // percent: the heavy gait at Max, the food coma's drunkness
int g_strength = 100;      // percent, all effects
bool g_condOn = true;      // conditioning eases the debuffs and adds to the buffs
int g_charStrength[2] = {100, 100};  // Profiles: each character's own strength, percent
int g_diff[2] = {1, 1};              // and difficulty: 0 Casual, 1 Realistic, 2 Hardcore
// All effects for a character: Strength, their own strength and their difficulty.
float strengthK(int who) {
    const int w = who == JASON ? JASON : LUCIA;
    return g_strength / 100.f * g_charStrength[w] / 100.f * g_cfg.diff[std::max(0, std::min(2, g_diff[w]))];
}
int g_testStage = -1;      // -1: the real stage
bool tryable() {  // (0.71.13) Tools > Try: done by the effects' tick, so say why nothing happens
    if (g_on && g_enabled && !g_profile) return true;
    notifyf("Living Large: needs Effects on (Movement and Strength) and Mod Profile Full");
    return false;
}

// ---- state ----------------------------------------------------------------------------------------------------------
struct Run {
    Ped ped;
    int who = -1, stage = -1;
    float deb = 0, buf = 0;  // debuff and buff strength now (0 .. about 1 at Max, more with Strength over 100 %)
    float breath = 0;        // 0-100 used; the game's stamina is kept in step with it
    double windedUntil = 0;  // walk only until then
    bool recovering = false; // after running out: no sprint until breath is back under recover_to
    double limpUntil = 0;    // walk only after a hard landing
    bool wasJump = false, wasClimb = false;
    // tall walls: where a climb (not a vault) started, and when it was last given up
    float climbFromZ = 0, climbTop = 0, cutX = 0, cutY = 0;
    bool climbing = false, letUp = false;
    double climbCutAt = -100, climbEndAt = -100;
    // the game's stamina: read, trusted once seen full at rest, pushed down to match breath
    float gameSt = -1, gameMax = -1;
    bool staminaTrusted = false, pushing = true, pushedLast = false;
    float usedBeforePush = 0;
    float pushTarget = 0;
    int pushBad = 0;
    double nextLog = 0;
    // the animation being slowed: which, since when, from what height, and whether it was let go at full speed
    int act = 0;
    double actSince = 0, actCheckAt = 0;
    float actZ = 0;
    bool actFree = false;
    // camera: how strong each part of the sway is now (eased), and when the next small jolt goes
    float swayRun = 0, swayAim = 0, swayDizzy = 0;
    double nextJolt = 0;
    double nextBob = 0, nextSway = 0, nextDizzy = 0, nextSlow = 0, nextSweat = 0, nextFoot = 0;
    float sweat = 0;
    bool sweatSet = false, rateSet = false, blendSet = false, staminaSet = false, regenSet = false, underSet = false;
    float blendCap = 3.f;  // (0.71.11) the top speed we hold while blendSet
    float blendTheirs = 0.f;  // (0.71.13) a limit someone else held as ours started (given back as ours ends); 0: none
    int ragdoll = 0;
    int lastHp = -1;
    bool inAir = false, haveZ = false;
    float lastZ = 0, topZ = 0, fallSpeed = 0;
    Entity target;
    int targetHp = -1;
    Vehicle bike;
    float bikeMod = 0;
    float exert = 0;  // seconds of recent effort, for Second Wind
    double windUntil = 0, windReady = 0;
    int tier = -1;
    float rate = 1;
    bool hot = false, shaded = false;  // (0.73.73) shaded: the midday heat would be on, but the shade takes it
    // rest spots, heat strain, body check, the breath bar
    bool sitting = false, wasJumpLife = false;
    float heatLoad = 0;
    double strainUntil = 0;
    double nextBody = 0;
    std::vector<std::pair<Entity, double>> knocked;
    // catching breath: 1 wanted (the next stop), 2 playing, 3 being left; panting; heavy gait; food coma
    int catchState = 0;
    double catchSince = 0, stillSince = -1, nextPant = 0, nextGait = 0, comaUntil = 0, comaTotal = 0, limpShow = 0, catchLeft = 0, nextComaLog = 0, gaitOff = 0;
    bool runWas = false, catchKnown = false;
    double limpHold = -1, stickSince = -1;  // a hard landing whose limp waits for the first steps; since when the stick is held
    float footWas = 0, hitch = 1, leanSide = 0, leanFwd = 0, leanTo = 0;
    float posture = 0, waddle = 0;          // as shown now, eased
    uint32_t seenTask = 0;
    int seenTasks = 0, lastTimer = 0, seated = -1;    // seated: in a vehicle, -1 not known yet
    float dip = 0, dipAt = 1e9f, dipX = 0, maxSt = 0;           // a dip running: how strong, how far into it (seconds)
    int maxHp = 0;
    double pressAt = -100, outAt = -100, besideAt = -1, enterAt = -1, dippedAt = -100;                              // since when they are getting into one
    bool dipped = false;                              // this time in, the dip has been
    Vehicle ride;
    double nextProbe = 0, landedAt = -10;
    double fightUntil = 0, nextFight = 0, easeFrom = -1;  // in a fight until then; the way out of an idle is eased since
    bool walkLifted = false;  // (0.73.59) a walk-hold made a run by Never Stuck now, for the log
    bool wallTired = false;  // Tools > Lean on Wall: the tired ones
    float wallFaces = 0, wallStands = 0, wallGround = 0;
    bool leisure = false, atWall = false;  // leaning without being out of breath; this idle is one at a wall
    double wallNext = 0;
    double turnAt = -1;  // turning to the way an idle at a wall faces, since when (0.33.3)
    bool wayTold = false;
    bool catchFast = false, catchAsked = false, catchOut = false;  // out in a hurry; the tasks cleared; the game seen playing the way out
    uint32_t catchHash = 0, catchLast = 0;
    bool catchLow = false;        // on the ground
    double catchDone = -1;        // breath is back since then: the idle plays to its end
    double catchGone = -1;
    int strideSide = 0, strides = 0;  // steps seen since a hard landing
    bool hurtDown = false;
    int limpSteps = 0;
    bool gaitSet = false, drunkSet = false;
    float eaten = 0;
};
Run g_run;
double g_frameDt = 0;
struct Mate { Ped ped; int who = -1; bool set = false; double scanAt = 0; };
Mate g_mate;

float lerpf(float a, float b, float t) { return a + (b - a) * std::min(1.f, std::max(0.f, t)); }
float partOfMax(int s) { return s <= kVanillaMax ? 0.f : float(s - kVanillaMax) / float(kStages - 1 - kVanillaMax); }
int tierOf(int s) { return s < 0 ? -1 : s <= kVanillaMax ? 0 : s <= 7 ? 1 : s <= 12 ? 2 : 3; }
const char* const kTier[] = {"no weight effects", "Chubby", "High", "Max"};
bool alive(const Entity& e) { return e.valid() && ENTITY::DOES_ENTITY_EXIST(e); }
float rnd01() {
    thread_local bool seeded = false;  // (until 0.33.2 unseeded: the same choices in the same order after every start)
    if (!seeded) {
        LARGE_INTEGER t;
        QueryPerformanceCounter(&t), srand(unsigned(t.QuadPart ^ (t.QuadPart >> 32))), rand(), seeded = true;
    }
    return float(rand() % 1000) / 1000.f;
}
int shakeId() {
    static const int id = int(cfit::joaat("JOLT_SHAKE"));
    return id;
}
uint64_t modelOf(const Entity& e) { return e.valid() ? vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e) : 0; }  // GET_ENTITY_MODEL, 64-bit key
bool on(Group g) { return g_group[g]; }
#include "seats.inc"
int g_sneak = 100;       // (0.73.0) Loud Sneaking, percent
float g_sneakNow = 0;    // how loud the crouched steps are now (0-2), eased: people.inc
bool inScenario(const Ped& p) {  // (0.71.4) asked up to 9 times a frame for the same one: kept for the frame
    static Ped who;
    static double at = -1;
    static bool was = false;
    if (p == who && at == g_now) return was;
    who = p, at = g_now;
    return was = PED::IS_PED_USING_ANY_SCENARIO(p, FALSE) || TASK::IS_PED_ACTIVE_IN_SCENARIO(p, FALSE);
}
bool winded() { return g_now < g_run.windedUntil || g_now < g_run.limpUntil || g_now < g_run.strainUntil; }
constexpr double kWalkMost = 6.0;  // (0.73.59) the longest she is ever held to a walk in one go (seconds)
bool secondWind() { return g_now < g_run.windUntil; }

// The debuff strength for a character at a stage: the stage's share of Max, the strengths, conditioning and Second Wind.
float debOf(int who, int s, bool wind) {
    float k = partOfMax(s) * strengthK(who);
    if (g_condOn && who >= 0) k *= 1.f - g_cfg.condEase * life::cond(who) / 100.f;
    if (wind) k *= 1.f - g_cfg.windEase;
    return k;
}
// The buff strength: the stage's share of Max, the strengths, and conditioning on top.
float bufOf(int who, int s) {
    float k = partOfMax(s) * strengthK(who);
    if (g_condOn && who >= 0) k *= 1.f + g_cfg.condBuff * life::cond(who) / 100.f;
    return k;
}

// ---- undo ------------------------------------------------------------------------------------------------------------
// What we set on a ped, put back. The ped may be gone (a world reload): then there is nothing to put back.
// The body's radius (0.51.0). The game keeps it about 30 cm off walls, further than any belly reaches. SET_PED_CAPSULE writes a wish beside the game's own radius,
// and 0 means no wish: nothing of the game's is changed, and giving it back is that 0. Only while something is straight ahead of a slow walk.
float g_capIs = 0;  // what we asked for; 0: nothing
bool g_nearWalls = true;
double g_capSeen = -10;
void capsuleOff(const Ped& p) {
    if (g_capIs > 0 && alive(p)) PED::SET_PED_CAPSULE(p, 0.f, FALSE);
    g_capIs = 0, cfit::g_capNow.store(0.f);
}
void capsuleTick(const Ped& p, bool may, float much, float dt) {
    constexpr float kUsual = 0.30f;
    static Ped was;
    static bool clean = false;
    if (!clean || !(was == p)) PED::SET_PED_CAPSULE(p, 0.f, FALSE), g_capIs = 0, was = p, clean = true;  // (whatever a crash may have left)
    const float reach = cfit::g_reachOut.load(std::memory_order_relaxed);
    float to = kUsual;
    if (may && g_nearWalls && much > 0 && reach > 0.10f && g_now - g_capSeen < 0.35) to = std::min(kUsual, std::max(0.17f, reach + 0.018f - (0.015f + 0.020f * std::min(3.f, much))));
    if (g_capIs <= 0 && to > kUsual - 0.005f) return;
    if (g_capIs <= 0) g_capIs = kUsual, logf("walls: the body may get nearer: radius %.2f m (the belly reaches %.2f)", to, reach);
    g_capIs += std::max(-0.8f * dt, std::min(0.35f * dt, to - g_capIs));  // out again slowly: never thrown off a wall
    if (g_capIs > kUsual - 0.003f && to > kUsual - 0.005f) { capsuleOff(p); return; }
    PED::SET_PED_CAPSULE(p, g_capIs, FALSE), cfit::g_capNow.store(g_capIs, std::memory_order_relaxed);
}
bool ray(const Vector3& a, const Vector3& b, const Ped& me, float* hitAt, float* normal);
Vector3 vec3(float x, float y, float z);
// A counter, a table, a rail or a wall near the chest (0.52.0): looked for in five directions, one after the other: straight down for a top, then level under it for
// its edge; no top: level at the chest, for a wall. The nearest one goes to the pose (cfit::g_desk...), which keeps the chest, and seated the belly, out of it.
struct Desk { float n[2] = {}, at = 9.f, top = 0; double seen = -10; } g_desks[5];
void deskTick(const Ped& me, const Vector3& here, const Vector3& fw, bool may, bool seated, bool keeps) {
    static double look = 0, some = -10;
    static int turn = 0;
    const int64_t nowUs = int64_t(cfit::clockNow() * 1e6);
    if (!may) { cfit::g_deskAt.store(9.f, std::memory_order_relaxed); for (Desk& d : g_desks) d.seen = -10; return; }
    if (keeps) {  // (something in the hands gets in the way of looking: seated what was there still is)
        for (Desk& d : g_desks) if (d.seen > 0) d.seen = g_now;
        return cfit::g_deskSeen.store(nowUs, std::memory_order_relaxed);
    }
    const float fl = std::sqrt(fw.x * fw.x + fw.y * fw.y);
    if (g_now < look || !(fl > 0.1f)) return;
    look = g_now + (g_now - some < 3.0 || !seated ? 0.05 : 0.15);
    static const float kWay[5] = {0.f, 0.70f, -0.70f, 1.45f, -1.45f};
    turn = (turn + 1) % 7;
    const int i = turn < 5 ? turn : 0;  // (straight ahead more often)
    const float fx = fw.x / fl, fy = fw.y / fl, cs = std::cos(kWay[i]), sn = std::sin(kWay[i]), dx = fx * cs + fy * sn, dy = fy * cs - fx * sn;  // (to the right: above 0)
    const float hips = here.z + std::min(0.3f, std::max(-0.8f, cfit::g_pelvisUp.load(std::memory_order_relaxed)));
    float p[3], nn[3], top = 0, found = 0;
    for (float far_ : {0.27f, 0.44f}) {
        const float x = here.x + dx * far_, y = here.y + dy * far_;
        if (ray(vec3(x, y, hips + 0.70f), vec3(x, y, hips + 0.08f), me, p, nn) && nn[2] > 0.8f && p[2] < hips + 0.68f) { top = p[2], found = far_; break; }
    }
    Desk& d = g_desks[i];
    d.seen = -10;
    const float z = found > 0 ? top - 0.025f : here.z + std::min(0.7f, std::max(0.1f, cfit::g_chestUp.load(std::memory_order_relaxed)));
    if (ray(vec3(here.x, here.y, z), vec3(here.x + dx * 0.70f, here.y + dy * 0.70f, z), me, p, nn)) {
        float nx = -nn[0], ny = -nn[1];
        const float l = std::sqrt(nx * nx + ny * ny);
        if (l > 0.7f && (nx * dx + ny * dy) / l > 0.6f) {
            nx /= l, ny /= l;
            const float at = (p[0] - here.x) * nx + (p[1] - here.y) * ny;
            if (at > 0.05f) d.n[0] = nx * fy - ny * fx, d.n[1] = nx * fx + ny * fy, d.at = at, d.top = found > 0 ? top - here.z : 9.f, d.seen = g_now;
        }
    } else if (found > 0) d.n[0] = sn, d.n[1] = cs, d.at = std::max(0.10f, found - 0.08f), d.top = top - here.z, d.seen = g_now;  // (a thin top: its edge is before where it was found)
    const Desk* best = nullptr;
    float least = 9.f;
    for (int j = 0; j < 5; ++j) if (const float c = g_desks[j].at + 0.12f * std::fabs(kWay[j]); g_now - g_desks[j].seen < 1.2 && c < least) least = c, best = &g_desks[j];
    if (best) some = g_now;
    cfit::g_deskN[0].store(best ? best->n[0] : 0.f, std::memory_order_relaxed), cfit::g_deskN[1].store(best ? best->n[1] : 1.f, std::memory_order_relaxed);
    cfit::g_deskTop.store(best ? best->top : 0.f, std::memory_order_relaxed), cfit::g_deskAt.store(best ? best->at : 9.f, std::memory_order_relaxed), cfit::g_deskSeen.store(nowUs, std::memory_order_relaxed);
    static double say = 0;
    static int lines = 0;
    if (g_now >= say && lines < 60) {
        const float most = cfit::g_deskMost.exchange(0.f), leant = cfit::g_deskLeant.exchange(0.f);
        say = g_now + 4.0;
        if (best && most > 0.004f) ++lines, logf("chest: %s %.2f m away, %.0f cm above the hips: %.0f mm deep without this, the torso kept back %.1f deg%s", best->top > 5.f ? "a wall" : "a surface", best->at, best->top > 5.f ? 0.f : (best->top + here.z - hips) * 100.f, most * 1000.f, leant * 57.3f, seated ? ", seated" : "");
    }
}
struct Move;
void moveOver();  // (move.inc)
void shelfOver();  // (shelf.inc)
// (0.73.5) Insert frees the mod without a word, and natives can't be called then: what of ours is on in the game is written down (left_on.ini)
// as it goes on and off, and the next copy takes it off before anything else: the food coma's drunk sway (0.73.56) and the belly shelf's thing
// while it is out (shelf=<handle> <handle> <process id>, 0.73.25). Copies up to 0.73.56 also wrote "stance=1" for the run key's combat stance
// (gone in 0.73.57, crouch.inc): one found is taken off once.
bool g_leftSway = false;
bool g_leftUndone = false;  // (0.73.56) leftOnUndo done for this start (was once per copy: a switch off and on in Kerosene skipped it)
void leftOnWrite() {
    const std::wstring p = wpath(g_dir + "left_on.ini");
    if (!g_leftSway) { DeleteFileW(p.c_str()); return; }
    std::ofstream f(p, std::ios::trunc);
    if (!f) return;
    f << "# Living Large: what of the mod's is on in the game now; the next start takes it off. Written by the mod.\nsway=" << int(g_leftSway) << "\n";
}
void leftOnSway(bool on) { if (g_leftSway != on) g_leftSway = on, leftOnWrite(); }
void swayOff(const Ped& me);
void leftOnUndo(const Ped& me) {
    if (g_leftUndone || !alive(me)) return;
    const auto kv = readIni(g_dir + "left_on.ini");
    // (0.73.57) Flag 535 is no longer looked at: nothing of ours has set it since 0.73.5, and one found on is the game's or another mod's
    // (Kerosene's Sprint Indoors sets it). The combat stance only if an older copy wrote that it was on, and only once she stands: switching
    // it, on or off, asks for the standing stance (crouch.inc)
    const bool stance = kv.count("stance") && kv.at("stance") == "1", sway = kv.count("sway") && kv.at("sway") == "1";
    if (stance) {
        int in = 0, asked = 0;
        if (cfit::stanceOf(me, in, asked) && (in != 0 || asked != 0)) return;  // (the next frame asks again; not readable: at once, as before)
    }
    g_leftUndone = true;
    if (!stance && !sway) return;
    if (stance) PED::SET_PED_USING_ACTION_MODE(me, FALSE, -1);
    if (sway) swayOff(me);  // (0.73.56)
    g_leftSway = false, leftOnWrite();
    logf("start: the last copy left on%s%s: taken off", stance ? " the run key's combat stance" : "", sway ? " the food coma's drunk sway" : "");
}
// (0.73.56) The food coma's drunk sway off: the level to sober first, then let go, so nothing of it stays with the game. What the
// game says of her afterwards goes in the log, to see whether its own drunkenness (and its hiccups) went with it.
void swayOff(const Ped& me) {
    if (!alive(me)) return;
    PED::_SET_PED_DRUNKNESS(me, TRUE, 0.f);
    ourSway(me, FALSE, 0.f);
    leftOnSway(false);
    static int told = 0;
    if (told++ < 20) logf("effects: drunk sway let go (the game now says %.2f, drunk %d)", PED::_GET_PED_DRUNKNESS(me), int(PED::_IS_PED_DRUNK(me) != FALSE));
}
// (0.73.56) Insert: ViceHook's unload handler, on the script thread while natives still work. Up to now the sway stayed on in the
// game when Insert came during a food coma (no log here: Kerosene may be gone; left_on.ini still says so if this fails)
void swayUnload() {
    if (!g_run.drunkSet || !alive(g_run.ped)) return;
    PED::_SET_PED_DRUNKNESS(g_run.ped, TRUE, 0.f), PED::_SET_PED_DRUNKNESS(g_run.ped, FALSE, 0.f);
    g_run.drunkSet = false, leftOnSway(false);
}
// ---- the top-speed limit (0.71.11) ----------------------------------------------------------------------------------
// In GTA VI SET_PED_MAX_MOVE_BLEND_RATIO doesn't last a frame: it holds the limit, and marks it held, until
// PED::_0x213B0A1D34B279B2 (no name yet) lets go. While the mark is on, the game stops putting the limit back to 3.0 each
// frame (topSpeedOf), so its own short limits stay for good. Up to 0.71.10 we let go by setting 3.0, which kept the mark,
// and a 1.25 from one of the game's movement helpers then stayed on Lucia, with the mod off too, until the game closed.
// Now ours is set once as a spell starts (or its limit changes) and let go with the clear call as it ends.
using cfit::topSpeedOf;
using cfit::topSpeedText;
bool g_topSaid = false;  // the game's own limit over ours already logged for this hold
double g_topOffAt = -1;  // (0.71.13) since when the game's limit has read off ours during a hold; -1: it hasn't
void holdTop(Run& r, const Ped& me, float cap) {
    if (r.blendTheirs > 0) cap = std::min(cap, r.blendTheirs);  // (0.71.13) never above a limit someone else holds
    if (r.blendSet && std::fabs(r.blendCap - cap) < 0.001f) {
        // held already. Twice a second (read only): if the game wrote a limit of its own over ours, or took our mark off,
        // for more than about a second, ours goes in again (0.71.13: while our mark is on, the game's reset that would
        // clear its own 1.25 waits, so that 1.25 stayed until the spell ended: no running for up to 2 minutes)
        static double look = 0;
        if (g_now >= look) {
            look = g_now + 0.5;
            float lim = 0;
            bool held = false;
            if (topSpeedOf(me, lim, held) && (std::fabs(lim - cap) > 0.01f || !held)) {
                if (!g_topSaid) {
                    g_topSaid = true;
                    static int told = 0;
                    if (told++ < 40) logf("top speed: the game wrote %.2f over ours (%.1f) while we hold it (mark %s)", lim, cap, held ? "on" : "OFF");
                }
                if (g_topOffAt < 0) g_topOffAt = g_now;
                else if (g_now - g_topOffAt > 1.0) {
                    ourTopSpeed(me, cap);
                    g_topOffAt = -1, g_topSaid = false;
                    static int told = 0;
                    if (told++ < 40) logf("top speed: ours (%.1f) put back over the game's %.2f", cap, lim);
                }
            } else g_topOffAt = -1;
        }
        return;
    }
    const bool had = r.blendSet;
    if (!had) {  // (0.71.13) a limit a game script already holds as ours starts: kept, and given back as ours ends
        float lim = 0;
        bool held = false;
        r.blendTheirs = topSpeedOf(me, lim, held) && held && lim > 0.f && lim < 2.999f ? lim : 0.f;
        if (r.blendTheirs > 0) {
            cap = std::min(cap, r.blendTheirs);
            static int told = 0;
            if (told++ < 20) logf("top speed: the game already holds %.2f: kept, ours goes no higher", lim);
        }
    }
    g_topOffAt = -1;
    ourTopSpeed(me, cap);
    r.blendSet = true, r.blendCap = cap, g_topSaid = false;
    static int told = 0;
    if (told++ < 60) logf("top speed: ours held at %.1f%s", cap, had ? " (changed)" : "");
}
void letGoTop(Run& r, const Ped& me, const char* why) {
    char was[40];
    topSpeedText(me, was, sizeof was);  // (0.71.13) read before: whose limit it was shows in the log
    const bool theirs = r.blendSet && r.blendTheirs > 0;
    if (theirs) ourTopSpeed(me, r.blendTheirs);  // (0.71.13) theirs back, held as they had it
    else ourTopFree(me);
    static int told = 0;
    if (told++ < 60) {
        char ours[16];
        if (r.blendSet) snprintf(ours, sizeof ours, "%.1f", r.blendCap);
        else snprintf(ours, sizeof ours, "not held");
        if (theirs) logf("top speed: let go (%s; ours was %s); the game's limit was %s: its own %.2f held again", why, ours, was, r.blendTheirs);
        else logf("top speed: let go (%s; ours was %s); the game's limit was %s, its own from the next frame", why, ours, was);
    }
    r.blendSet = false, r.blendCap = 3.f, r.blendTheirs = 0.f, g_topSaid = false, g_topOffAt = -1;
}
// Once for each character after the mod starts, switched on or off: a mark left by 0.71.10 or older is taken off, so the
// game's own reset works again without closing the game. (A game script holding a limit at that moment would lose it.)
void repairTop(const Ped& me) {
    // (0.71.13) the last 8 seen, in turn: up to 0.71.12 only the first 4 were kept, and from a 5th character handle (save
    // loads, deaths) this ran every frame: a log line a frame, and our own slowdown let go the frame after it was set
    static Ped seen[8];
    static int n = 0;
    for (int i = 0; i < std::min(n, 8); ++i)
        if (seen[i] == me) return;
    seen[n++ % 8] = me;
    if (g_run.blendSet && g_run.ped == me) return;  // ours: never undone here
    static int told = 0;
    if (told++ >= 20) return;  // the log and the repair: at most 20 characters a run
    float lim = 0;
    bool held = false;
    const bool read = topSpeedOf(me, lim, held);
    if (read && !held) {
        char now[40];
        logf("top speed: found %s, nothing to repair", topSpeedText(me, now, sizeof now));
        return;
    }
    ourTopFree(me);
    if (read) logf("top speed: found %.2f HELD (left by an older version, or a script): let go; the game puts its own back from the next frame", lim > 1e30f ? 99.f : lim);
    else logAlways("top speed: can't be read here; let go anyway");
}
void release(Run& r) {
    if (r.blendSet && alive(r.ped)) letGoTop(r, r.ped, "the mod let go of the character");  // (0.71.13) first: nothing before it can skip it
    moveOver();
    cfit::g_leanSide.store(0.f), cfit::g_leanFwd.store(0.f), cfit::g_easeLag.store(0.f);
    cfit::g_breathAmt.store(0.f), cfit::g_chestAmt.store(0.f), cfit::g_waddle.store(0.f), cfit::g_posture.store(0.f), cfit::g_onSpot.store(0.f), cfit::g_tiredStand.store(0.f);
    const bool here = alive(r.ped);
    cfit::g_hangAmt.store(0.f), cfit::g_deskAt.store(9.f), capsuleOff(r.ped);
    if (here) {
        if (r.rateSet) ourPace(r.ped, 1.0f);
        if (r.staminaSet) PED::_SET_STAMINA_DEPLETION_MULTIPLIER(r.ped, 1.0f), PED::_SET_STAMINA_RECHARGE_MULTIPLIER(r.ped, 1.0f);
        if (r.underSet) PED::SET_PED_MAX_TIME_UNDERWATER(r.ped, g_cfg.underBase);
        if (r.sweatSet) PED::SET_PED_SWEAT(r.ped, 0.f);
        if (r.ragdoll) ourRagdollOff(r.ped, Hash(r.ragdoll));
        if (r.gaitSet) ourHurtWalk(r.ped, FALSE, 0.f);
        if (r.drunkSet) swayOff(r.ped);
        PED::_RESTORE_PED_STAMINA(r.ped, 100.f);  // (0.69.3) whatever an older version took of the game's stamina, back
        if (r.catchState == 2) ourClearTasks(r.ped, FALSE, FALSE);
    }
    if (r.regenSet) PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(PLAYER::GET_PLAYER_INDEX(), 1.0f);
    if (alive(r.bike)) VEHICLE::MODIFY_VEHICLE_TOP_SPEED(r.bike, 0.f);
    const int tier = r.tier;
    r = Run{};
    r.tier = tier;  // a tier notice only when the stage really changes, not after every pause
}
void releaseMate() {
    if (g_mate.set && alive(g_mate.ped)) PED::SET_PED_MOVE_RATE_OVERRIDE(g_mate.ped, 1.0f);
    g_mate = Mate{};
}
// Everything off (the addon or its effects switched off, the played ped not Jason or Lucia, unloading).
void off() {
    shelfOver();
    g_sneakNow = 0, g_crouched = false, g_gunUp = false, cfit::g_gunUp.store(0.f);
    if (g_run.ped.valid() || g_run.regenSet || g_run.bike.valid()) release(g_run);
    if (g_mate.ped.valid()) releaseMate();
}

// ---- the other character, for Companion ------------------------------------------------------------------------------
// GET_PED_NEARBY_PEDS writes a pointer to the game's own array into the first cell (Kerosene's game.cpp, 2026-12-02):
// {type, ?, count, ?, element type, then 16-byte references from qword 5}.
bool readableMem(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
            !(mi.Protect & 0xEE))
            return false;
    return true;
}
// Every ped near me (fn returns true to stop).
template <class F> void forNearby(const Ped& me, F fn) {
    alignas(16) uint64_t buf[8] = {};
    PED::GET_PED_NEARBY_PEDS(me, reinterpret_cast<Any>(buf), -1);
    const uint64_t arr = buf[0];
    if (!readableMem(arr, 0x30)) return;
    const uint64_t* q = reinterpret_cast<const uint64_t*>(arr);
    const uint64_t count = q[2];
    if (count == 0 || count > 512 || !readableMem(arr + 0x28, size_t(count) * 16)) return;
    for (uint64_t i = 0; i < count; ++i) {
        Ped e;
        e.a = q[5 + i * 2], e.b = q[6 + i * 2];
        if (e != me && alive(e) && ENTITY::IS_ENTITY_A_PED(e) && fn(e)) return;
    }
}
Ped findMate(const Ped& me, int other) {
    Ped found;
    forNearby(me, [&](const Ped& e) { return whoOf(e) == other ? (found = e, true) : false; });
    return found;
}
// The doubles of the played character (a wardrobe's, a scene's): the same sweat, and the waddle by how they walk themselves (0.34.4). Their
// speed is the scene's: never ours.
float g_twinWaddle = 0;  // at a walk
void twinsTick(const Ped& me, float dt, float sweat) {
    static std::vector<std::pair<Ped, uintptr_t>> found;
    static std::vector<uintptr_t> wet;
    static double scanAt = 0, sweatAt = 0;
    static int told = 0;
    if (g_twins.empty()) { found.clear(), wet.clear(); return; }
    if (g_now >= scanAt) {
        scanAt = g_now + 0.5;
        found.clear();
        forNearby(me, [&](const Ped& e) {
            const uintptr_t at = guardedResolve(e.a, e.b);
            for (const auto& t : g_twins) if (at && t.ped == at) found.push_back({e, at});
            return found.size() >= g_twins.size();
        });
        if (told < 10 && !found.empty() && wet.empty()) ++told, logf("double: %d of %d found nearby: sweat and waddle go along", int(found.size()), int(g_twins.size()));
    }
    const bool now = g_now >= sweatAt;
    if (now) sweatAt = g_now + 0.5;
    for (const auto& f : found) {
        if (!alive(f.first)) continue;
        const float v = ENTITY::GET_ENTITY_SPEED(f.first);
        for (auto& l : cfit::g_lives)
            if (l.ped == f.second && l.skel) {
                const float w = l.waddle.load(std::memory_order_relaxed), to = v > 0.4f && v < 4.f && !g_scene ? g_twinWaddle : 0.f;
                l.waddle.store(w + (to - w) * (1.f - std::exp(-dt / 0.4f)), std::memory_order_relaxed);
            }
        const bool was = std::find(wet.begin(), wet.end(), f.second) != wet.end();
        if (now && (sweat > 0.5f || was)) {
            PED::SET_PED_SWEAT(f.first, sweat);
            if (!was) wet.push_back(f.second);
        }
    }
}
void mateTick(const Ped& me, int who) {
    if (!on(COMPANION)) {
        if (g_mate.ped.valid()) releaseMate();
        return;
    }
    const int other = 1 - who;
    if (g_now >= g_mate.scanAt || (g_mate.ped.valid() && !alive(g_mate.ped))) {  // (0.30.7 and before searched every update while nobody was there)
        g_mate.scanAt = g_now + 2.0;
        const Ped p = findMate(me, other);
        if (p != g_mate.ped) {
            if (g_mate.set && alive(g_mate.ped)) PED::SET_PED_MOVE_RATE_OVERRIDE(g_mate.ped, 1.0f);
            if (p.valid()) logf("effects: %s is around (Companion)", whoName(other));
            g_mate.ped = p, g_mate.who = other, g_mate.set = false;
        }
    }
    if (!alive(g_mate.ped)) return;
    const float rate = std::max(0.4f, 1.f - g_cfg.companionSlow * debOf(other, stageOf(other), false));
    if (rate < 0.999f) PED::SET_PED_MOVE_RATE_OVERRIDE(g_mate.ped, rate), g_mate.set = true, actedFor("Companion", float(g_frameDt));
    else if (g_mate.set) PED::SET_PED_MOVE_RATE_OVERRIDE(g_mate.ped, 1.0f), g_mate.set = false;
}

// ---- the tick --------------------------------------------------------------------------------------------------------
std::string summary(int s);
void tierNotice(int s) {
    const int t = tierOf(s);
    if (t == g_run.tier) return;
    const bool first = g_run.tier < 0;
    const int was = g_run.tier;
    g_run.tier = t;
    if (!first && t > was) tips::due(tips::TIER);  // (0.73.5)
    if (first || !on(NOTICES)) return;
    if (t == 0) newsf(news::MILESTONE | news::OWN | news::FITNESS, "Fitness: back to the game's own movement.");  // (0.73.67: the Fitness app's card)
    else newsf(news::MILESTONE | news::OWN | news::FITNESS, "Fitness: now moving at the %s tier. %s", kTier[t], summary(s).c_str());
    acted("Tier Notices");
}

// The game's own controls: whatever pad it is. (getPadState sees a PlayStation pad only where the layer reads it through SDL; larp
// read this player's DualShock 4 itself, and 0.30.0 never saw the stick.) The names are in the 1.0.2.1 executable.
float ctl(const char* name) {
    const float v = PAD::GET_CONTROL_NORMAL(0, Hash(cfit::joaat(name)));
    return std::isfinite(v) ? v : 0.f;
}
bool pressed(const char* name) { return PAD::IS_CONTROL_PRESSED(0, Hash(cfit::joaat(name))) != FALSE; }
bool stickPushed() { return std::fabs(ctl("INPUT_MOVE_LR")) > 0.3f || std::fabs(ctl("INPUT_MOVE_UD")) > 0.3f; }
// L3 or the sprint button, down now.
bool runPressed() {
    VhPad pad;
    return pressed("INPUT_SPRINT") || pressed("INPUT_FRONTEND_LS") || pressed("INPUT_SCRIPT_LS") || (getPadState(&pad) && (pad.buttons & 0x0040));
}

// Whether an animated scene would be the game's own: not our idles, getting into a vehicle, or food and drink in the hand.
bool sceneMayBe() {
    const Ped& me = g_run.ped;
    return alive(me) && g_run.catchState < 2 && !g_run.act && !PED::IS_PED_IN_ANY_VEHICLE(me, TRUE, FALSE, FALSE) && !TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE);
}
// The player wanting to do something now: the stick, a move key, A B X Y, the triggers or the mouse (to end catching breath).
bool moveInput() {
    if (stickPushed() || pressed("INPUT_JUMP") || pressed("INPUT_SPRINT") || pressed("INPUT_AIM") || pressed("INPUT_ATTACK")) return true;
    VhPad pad;
    if (getPadState(&pad) && (std::abs(int(pad.thumbLX)) > 7000 || std::abs(int(pad.thumbLY)) > 7000 || (pad.buttons & 0xF000) ||
                              pad.leftTrigger > 60 || pad.rightTrigger > 60)) return true;
    DWORD pid = 0;
    const HWND fg = GetForegroundWindow();
    if (!fg || !GetWindowThreadProcessId(fg, &pid) || pid != GetCurrentProcessId()) return false;
    for (int k : {int('W'), int('A'), int('S'), int('D'), VK_SPACE, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_LBUTTON, VK_RBUTTON})
        if (GetAsyncKeyState(k) & 0x8000) return true;
    return false;
}
// The game's eating scenarios (Kerosene's Animations list): standing, chair, armchair, bench, stool, curb, ground, ledge, wall.
const uint32_t kEat[] = {0xA399EA23u, 0x3ECE1504u, 0x81D23972u, 0xA57A1677u, 0x90012D10u, 0x1FE6514Du, 0x42621340u, 0xA0D0E293u, 0xADC6AB66u,
                         0xCE33FB04u, 0x45C811CDu, 0x3EF06DF2u, 0x5BA0ADA5u, 0xF79BEC95u, 0x82C879CBu, 0x93C3004Bu, 0x3BFD646Bu, 0xA0BAD646u};
bool eating(const Ped& me) {
    if (!PED::IS_PED_USING_ANY_SCENARIO(me, FALSE)) return false;
    for (uint32_t h : kEat)
        if (PED::IS_PED_USING_SCENARIO_HASH(me, Hash(h))) return true;
    return false;
}
// Which idle to catch breath in: one at random, not the last one, none that didn't start before.
std::vector<uint32_t> g_catchBad;
uint32_t pickCatch(int s, float breath, uint32_t last, bool fight, bool& low) {
    auto from = [&](const std::vector<uint32_t>& all, bool ground) {
        std::vector<uint32_t> v;
        for (size_t i = 0; i < all.size(); ++i) {
            if (std::find(g_catchBad.begin(), g_catchBad.end(), all[i]) != g_catchBad.end()) continue;
            if (ground && i > 0 && i + 1 == all.size() && s < g_cfg.lieFrom) continue;
            v.push_back(all[i]);
        }
        if (v.size() > 1) v.erase(std::remove(v.begin(), v.end(), last), v.end());
        return v.empty() ? 0u : v[std::min(v.size() - 1, size_t(rnd01() * float(v.size())))];
    };
    low = on(GROUND) && !fight && breath > 75.f && rnd01() < g_cfg.groundShare;
    uint32_t h = low ? from(g_cfg.catchGround, true) : 0;
    if (!h) low = false, h = from(g_cfg.catchStand, false);
    return h;
}
// ---- leaning on a wall (0.33.0) ----
// A wall near enough: flat, upright and standing on the same ground. Where to stand at it and which way to face for the game's idle.
bool g_wall = true;
int g_wallIdle = 0;          // seconds of standing still beside a wall after which they lean on it without being out of breath; 0: never
float g_wallGap = 0.35f;     // metres from the wall to the middle of the body
double g_wallAsk = -1;       // Tools > Lean on Wall
struct Wall { uint32_t hash = 0; Vector3 at; float heading = 0, far1 = 0, faces = 0, stands = 0; bool low = false; const char* side = ""; };  // heading, faces: degrees (the game counts in radians); faces: where they should look, stands: how high the body's middle is
// What an idle turned out to do with the place it is given, put right the next time: degrees, metres (0.33.2).
std::map<uint32_t, float> g_wallTurn, g_wallLift;
constexpr float kRad = 57.29578f;
float turnTo(float from, float to) { return std::fmod(to - from + 900.f, 360.f) - 180.f; }
bool ray(const Vector3& a, const Vector3& b, const Ped& me, float* hitAt, float* normal) {
    const int h = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(a, b, 1 | 16, me, 7);  // the map and props
    alignas(16) uint64_t hit[2] = {}, end[2] = {}, n[2] = {}, ent[2] = {};
    const uint32_t st = vh::invoke<uint32_t>(0xAEF704E212175383ull, h, hit, end, n, ent, FALSE);  // GET_SHAPE_TEST_RESULT (as Kerosene does it)
    if (st != 2 || !(hit[0] & 0xFF)) return false;
    memcpy(hitAt, end, 12), memcpy(normal, n, 12);
    return std::isfinite(hitAt[0] + hitAt[1] + hitAt[2] + normal[0] + normal[1] + normal[2]);
}
Vector3 vec3(float x, float y, float z) { Vector3 v; v.x = x, v.y = y, v.z = z; return v; }
// Which way to face at a wall whose surface looks to (nx, ny): 0 the back, 1 the left shoulder, 2 the right one against it (degrees).
float wallHeading(float nx, float ny, int how) {
    const float a = how == 0 ? std::atan2(-nx, ny) : how == 1 ? std::atan2(ny, nx) : std::atan2(-ny, -nx);
    return a * 57.29578f + (a < 0 ? 360.f : 0.f);
}
// (0.73.63) Why the last look found no wall, for the log (Lean When Idle failed without a word: the user saw her not lean "sometimes")
const char* g_wallWhy = "";
// (0.73.79) The 16 rays round the body that look for the nearest wall, a few a frame: all in one frame they were a hitch (24 blocking
// probes in all), every 10 s while she stood still for Lean When Idle. Done ahead of time, kept 2 s for where she stands.
struct Fan { Vector3 c{}; double done = -10; int i = 0; float best = 1e9f, P[3] = {}, N[3] = {}; bool on = false; } g_fan;
constexpr float kWallReach = 1.8f;
void fanStep(const Ped& me, int rays) {
    const Vector3 c = ENTITY::GET_ENTITY_COORDS(me, FALSE);  // (the middle of the body, about a metre up)
    if (!g_fan.on || (c.x - g_fan.c.x) * (c.x - g_fan.c.x) + (c.y - g_fan.c.y) * (c.y - g_fan.c.y) > 0.0625f || std::fabs(c.z - g_fan.c.z) > 0.3f || (g_fan.done >= 0 && g_now - g_fan.done > 1.5)) g_fan = Fan{}, g_fan.on = true, g_fan.c = c;  // (an old one: again)
    for (int k = 0; k < rays && g_fan.i < 16; ++k, ++g_fan.i) {
        const float a = float(g_fan.i) * 0.3926991f, x = std::cos(a), y = std::sin(a);
        const Vector3& o = g_fan.c;
        float p[3], n[3];
        if (!ray(vec3(o.x, o.y, o.z + 0.2f), vec3(o.x + x * kWallReach, o.y + y * kWallReach, o.z + 0.2f), me, p, n)) continue;
        const float d = std::sqrt((p[0] - o.x) * (p[0] - o.x) + (p[1] - o.y) * (p[1] - o.y));
        if (std::fabs(n[2]) > 0.20f || x * n[0] + y * n[1] > -0.5f || d >= g_fan.best) continue;  // (0.73.63: a little out of upright is still a wall, 0.12 before)
        g_fan.best = d, memcpy(g_fan.P, p, 12), memcpy(g_fan.N, n, 12);
    }
    if (g_fan.i >= 16 && g_fan.done < 0) g_fan.done = g_now;
}
bool findWall(const Ped& me, int s, Wall& w, bool tired, bool ground) {
    const Vector3 c = ENTITY::GET_ENTITY_COORDS(me, FALSE);  // (the middle of the body, about a metre up)
    g_wallWhy = "";
    const float reach = kWallReach;
    // (0.73.79) the fan done ahead of time here, or else now
    const bool fresh = g_fan.on && g_fan.i >= 16 && g_now - g_fan.done < 2.0 && (c.x - g_fan.c.x) * (c.x - g_fan.c.x) + (c.y - g_fan.c.y) * (c.y - g_fan.c.y) <= 0.0625f && std::fabs(c.z - g_fan.c.z) <= 0.3f;
    if (!fresh) g_fan = Fan{}, fanStep(me, 16);
    const float best = g_fan.best;
    float P[3], N[3];
    memcpy(P, g_fan.P, 12), memcpy(N, g_fan.N, 12);
    if (best > reach) return g_wallWhy = "nothing upright within 1.8 m", false;
    const float nl = std::sqrt(N[0] * N[0] + N[1] * N[1]), nx = N[0] / nl, ny = N[1] / nl;
    // flat and whole where the body goes: at the hip and the shoulder, and to both sides (0.73.63: 10 cm of give, was 7; the sides at 28 cm,
    // then at 18 cm, so a door frame or a pillar's edge beside her no longer rules out the whole wall)
    for (int i = 0; i < 4; ++i) {
        const float up = i == 0 ? 0.45f : i == 1 ? -0.25f : 0.2f;
        bool ok = false;
        for (const float wide : {0.28f, 0.18f}) {
            const float to = i == 2 ? wide : i == 3 ? -wide : 0.f, x = P[0] - ny * to, y = P[1] + nx * to;
            float p[3], n[3];
            if (ray(vec3(x + nx * 0.5f, y + ny * 0.5f, c.z + up), vec3(x - nx * 0.15f, y - ny * 0.15f, c.z + up), me, p, n) && std::fabs((p[0] - P[0]) * nx + (p[1] - P[1]) * ny) <= 0.10f) { ok = true; break; }
            if (i < 2) break;
        }
        if (!ok) return g_wallWhy = i == 0 ? "not flat at the shoulder" : i == 1 ? "not flat at the hip" : "not flat to the side", false;
    }
    // Tired (0.33.2): the front against it, head down, or down on the ground with the back to it. Else the casual ones.
    const bool low = tired && ground;
    const float gap = g_wallGap + (tired && !ground ? 0.08f + 0.14f * partOf(s) : 0.05f * partOf(s));
    w.at = vec3(P[0] + nx * gap, P[1] + ny * gap, c.z), w.far1 = best;
    float here[3], there[3], n[3];  // the same ground there
    if (!ray(vec3(c.x, c.y, c.z), vec3(c.x, c.y, c.z - 2.f), me, here, n) || !ray(w.at, vec3(w.at.x, w.at.y, c.z - 2.f), me, there, n) || std::fabs(here[2] - there[2]) > 0.3f) return g_wallWhy = "the ground there is another height", false;
    w.at.z = there[2], w.stands = c.z - here[2];  // (the game wants the ground there: with the body's middle they floated, 0.33.1)
    static const uint32_t kPoses[3][2] = {{0xC5B2C76Au, 0xC5B2C76Au}, {0x8B90CC21u, 0xEDFDA589u}, {0xCFCF7AA5u, 0x45E20082u}};
    static const char* const kSide[3] = {"the back", "the left side", "the right side"};
    const float now = ENTITY::GET_ENTITY_HEADING(me) * kRad;
    const float away = wallHeading(nx, ny, 0);
    auto bad = [](uint32_t h) { return std::find(g_catchBad.begin(), g_catchBad.end(), h) != g_catchBad.end(); };
    auto use = [&](uint32_t h, const char* side, float faces, bool down) {
        w.hash = h, w.side = side, w.faces = faces, w.low = down;
        w.heading = std::fmod(faces + g_wallTurn[h] + 1080.f, 360.f), w.at.z += g_wallLift[h];
        return true;
    };
    if (low)
        for (uint32_t h : {rnd01() < 0.5f ? 0xC9EC1B0Fu : 0x928D0B65u, 0xC9EC1B0Fu, 0x928D0B65u})
            if (!bad(h)) return use(h, "the back, on the ground", away, true);
    // (heading: the way they face. Until 0.33.2 it went to the game in degrees, so they faced anywhere; sideways at most walls)
    if (tired && !bad(0x47C8A52Bu)) return use(0x47C8A52Bu, "the front", std::fmod(away + 180.f, 360.f), false);
    float least = 1e9f;
    Vector3 foot = w.at;
    for (int how = 0; how < 3; ++how) {  // the least turning, with some chance in it
        uint32_t h = kPoses[how][rnd01() < 0.5f ? 0 : 1];
        if (std::find(g_catchBad.begin(), g_catchBad.end(), h) != g_catchBad.end()) h = kPoses[how][h == kPoses[how][0] ? 1 : 0];
        if (std::find(g_catchBad.begin(), g_catchBad.end(), h) != g_catchBad.end()) continue;
        const float to = wallHeading(nx, ny, how);
        float turn = std::fabs(std::fmod(to - now + 540.f, 360.f) - 180.f) + 70.f * rnd01();
        if (turn < least) least = turn, w.at = foot, use(h, kSide[how], to, false);
    }
    if (!w.hash) g_wallWhy = "no lean the game would play there";
    return w.hash != 0;
}
// A food coma, from the stage: Tools > Big Meal, or a meal seen.
// The soft body takes a knock: which way it is pushed (world, about 1 long), and how hard (metres a second).
void shake(float x, float y, float z, float v) {
    v *= 1.5f * g_ripple / 100.f;
    if (v > 0.01f) cfit::knock(x * v, y * v, z * v), acted("Impact Ripple");
}
namespace perk { float comaBy(); float resist(); float rateBy(); float breathBy(double t); }
void startComa(int s, const char* why) {
    Run& r = g_run;
    if (!on(COMA) || s <= kVanillaMax) return;
    const float k = partOfMax(s);
    const float secs = lerpf(g_cfg.comaChubby, g_cfg.comaMax, k) * perk::comaBy();  // (0.61.0: a big eater's is shorter)
    if (secs <= 0) return;
    r.comaUntil = g_now + secs, r.comaTotal = secs;
    tips::due(tips::COMA);
    if (on(NOTICES)) newsf(news::TOAST, "Living Large: food coma (%.0f s)", secs);
    logf("effects: food coma for %.0f s (%s)", secs, why);
}

// (0.73.56) The breath bar is gone: the user, "The breath is already created and linked to the game's own stamina. Breath bar is no longer
// needed." The mod's breath shows in the game's stamina, and in the Breath status icon.

#include "move.inc"
#include "foods.inc"
#include "mood.inc"
#include "food.inc"
#include "shops.inc"
#include "perks.inc"
#include "slap.inc"
#include "squeeze.inc"
#include "people.inc"
#include "body.inc"
void moveOver() { g_move = Move{}, g_mood.ahead = 0, g_line[0] = g_line[1] = Said{}, g_squeeze = Squeeze{}, handsOff(), cfit::g_sitAmt.store(0.f), cfit::g_lapAmt.store(0.f), cfit::g_giveAmt.store(0.f), cfit::g_sideAmt.store(0.f), cfit::g_foreAmt.store(0.f), cfit::g_chestOn.store(0.f), cfit::g_armChest.store(0.f), cfit::g_legsAmt.store(0.f), cfit::g_wallAmt.store(0.f), cfit::g_backAmt.store(0.f), cfit::g_lieAmt.store(0.f), cfit::g_wheelAmt.store(0.f), cfit::g_peopleAmt.store(0.f), cfit::g_foldAmt.store(0.f), cfit::g_fullFirm.store(0.f), cfit::g_rockSide.store(0.f), cfit::g_rockFwd.store(0.f), cfit::g_stance.store(0.f); }
// (0.69.3) Square (the pad's X) with someone within 3 m: whether a hit came of it, and how things were. Read-only, mod on or off.
void meleeProbe(const Ped& me) {
    struct Hit { double at = -1; int no = 0; float dist = 9; bool foe = false, armed = false, aim = false, act = false, on = false, inMelee = false; int catchSt = 0; float st = 0, stMax = 0; uint32_t weapon = 0; };
    static Hit h;
    static bool was = false;
    static int no = 0, lines = 0;
    if (!alive(me) || lines >= 60) return;
    VhPad pad;
    const bool down = getPadState(&pad) && (pad.buttons & 0x4000);
    const bool hits = PED::IS_PED_RUNNING_MELEE_TASK(me) != FALSE || PED::IS_PED_PERFORMING_MELEE_ACTION(me, 0, 0) != FALSE;
    if (down && !was && h.at < 0 && !PED::IS_PED_IN_ANY_VEHICLE(me, TRUE, FALSE, FALSE)) {
        Hit n;
        const Vector3 here = ENTITY::GET_ENTITY_COORDS(me, FALSE);
        forNearby(me, [&](const Ped& e) {
            if (PED::IS_PED_DEAD_OR_DYING(e, TRUE)) return false;
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
            const float d = std::sqrt((q.x - here.x) * (q.x - here.x) + (q.y - here.y) * (q.y - here.y) + (q.z - here.z) * (q.z - here.z));
            if (d < n.dist) n.dist = d, n.foe = PED::IS_PED_IN_COMBAT(e, me) != FALSE;
            return false;
        });
        if (n.dist < 3.f) {
            alignas(16) uint64_t w[2] = {};
            WEAPON::GET_CURRENT_PED_WEAPON(me, reinterpret_cast<Any>(w), 0, TRUE);
            n.weapon = uint32_t(w[0]), n.at = g_now, n.no = ++no, n.on = g_enabled;
            n.armed = WEAPON::IS_PED_ARMED(me, 7) != FALSE, n.aim = PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX()) != FALSE;
            n.act = PED::IS_PED_USING_ACTION_MODE(me) != FALSE, n.inMelee = PED::IS_PED_IN_MELEE_COMBAT(me) != FALSE, n.catchSt = g_run.catchState;
            n.st = PED::_GET_PED_STAMINA(me), n.stMax = PED::_GET_PED_MAX_STAMINA(me);
            h = n;
        }
    }
    was = down;
    if (h.at < 0 || !(hits || g_now - h.at > 1.0)) return;
    ++lines, logf("melee probe %d (mod %s): %s after %.1f s; nearest %.1f m (%s), weapon %08X, armed %d, aiming %d, action mode %d, in melee %d, "
                  "catching breath %d, scenario %d, game stamina %.0f/%.0f, speed %.1f m/s", h.no, h.on ? "on" : "off", hits ? "a hit came" : "NO HIT", g_now - h.at,
                  h.dist, h.foe ? "fighting them" : "not fighting them", h.weapon, h.armed, h.aim, h.act, h.inMelee, h.catchSt, int(inScenario(me)), h.st, h.stMax,
                  ENTITY::GET_ENTITY_SPEED(me));
    h.at = -1;
}

// (0.73.79) The update's parts timed, for a slow one (the user: "refine anything that could create a hitch"): which part took it and
// how many calls into the game it made. sect(name) closes the part before it; the tick's caller reads them (slow update).
struct Sect { const char* name; double ms; uint64_t calls; };
Sect g_sect[32];
int g_nSect = 0;
int64_t g_sectAt = 0;
uint64_t g_sectCalls = 0;
const char* g_sectName = nullptr;
inline void sect(const char* name) {
    const int64_t n = perf::ticks();
    const uint64_t c = callcount::g_total.load(std::memory_order_relaxed);
    if (g_sectName && g_nSect < 32) g_sect[g_nSect++] = {g_sectName, perf::msOf(n - g_sectAt), c - g_sectCalls};
    g_sectAt = n, g_sectCalls = c, g_sectName = name;
}
void tick(const Ped& me, int who, double dtd) {
    g_nSect = 0, g_sectName = nullptr;
    sect("start");
    if (!g_profile && who >= 0) meleeProbe(me);  // (0.71.13) the run probe is retired: the cause was found in 0.71.11
    if (who >= 0 && alive(me)) repairTop(me);  // (0.71.11) mod on or off: it only undoes what older versions left
    if (!g_on || !g_enabled || g_profile || who < 0 || !alive(me)) return off();
    const int s = g_testStage >= 0 ? g_testStage : stageOf(who);
    if (s < 0) return off();
    Run& r = g_run;
    if (me != r.ped) {
        if (r.ped.valid()) release(r);
        r.ped = me;
        r.lastHp = ENTITY::GET_ENTITY_HEALTH(me);
    }
    r.who = who, r.stage = s;
    tierNotice(s);
    const float dt = float(std::min(0.1, std::max(0.0, dtd)));
    g_frameDt = dt;
    const bool wind = on(WIND) && secondWind();
    r.deb = debOf(who, s, wind);
    r.buf = bufOf(who, s);
    const float deb = r.deb, buf = r.buf;
    const int player = PLAYER::GET_PLAYER_INDEX();
    sect("gun and hands");  // (0.73.79) the slow parts, for the log
    {   // (0.73.59) the gun up (cfit::g_gunUp): every frame. Ours is out of the arms, the back and the hips at once, and comes back
        // over 0.6 s from half a second after it went down (the game lowers the gun over that).
        static double upAt = -100;
        static float amt = 0;
        // (aiming counts with a weapon in the hands: the game says "aiming" for the unarmed focus, L3+R3, too: the 0.73.55 run-key log)
        const bool up = ((PLAYER::IS_PLAYER_FREE_AIMING(player) || PLAYER::IS_PLAYER_TARGETTING_ANYTHING(player)) && WEAPON::IS_PED_ARMED(me, 7)) ||
                        PED::IS_PED_SHOOTING(me) || PED::IS_PED_RELOADING(me) || PED::IS_PED_AIMING_FROM_COVER(me) || PED::IS_PED_DOING_DRIVEBY(me);
        if (up) upAt = g_now;
        const bool holds = g_now >= upAt && g_now - upAt < 0.5;
        amt = holds ? 1.f : std::max(0.f, amt - float(std::min(0.1, std::max(0.0, dtd))) / 0.6f);
        // (0.73.77) The phone and looking at a thing in the hands: the game goes to a first-person view and brings the hand in front of it. The
        // user: "the mod's arm movement changes apply to both cases, thus sometimes completely moving away from the screen". So as with the gun:
        // the arms, the back and the hips the game's alone while she uses the phone, or the camera is at her eyes (within 0.45 m of them)
        static double handsAt = -100;
        static float hamt = 0;
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE), cam = CAM::GET_FINAL_RENDERED_CAM_COORD();
        const float ex = cam.x - at.x, ey = cam.y - at.y, ez = cam.z - (at.z + 0.65f);
        const bool phone = PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) != FALSE, eyes = ex * ex + ey * ey + ez * ez < 0.45f * 0.45f;
        if (phone || eyes) handsAt = g_now;
        const bool busy = g_now >= handsAt && g_now - handsAt < 0.5;
        hamt = busy ? 1.f : std::max(0.f, hamt - float(std::min(0.1, std::max(0.0, dtd))) / 0.6f);
        {
            static int toldH = 0;
            if (busy != g_handsView && toldH < 40) ++toldH, logf("hands: %s", busy ? (phone ? "the phone: the arms, the back and the hips the game's alone" : "a first-person view (the camera at her eyes): the arms, the back and the hips the game's alone") : "the view is back: ours back over 0.6 s");
            g_handsView = busy;
        }
        cfit::g_gunUp.store(std::max(amt, hamt), std::memory_order_relaxed);
        {   // (0.73.78) sitting or lying: the arms' angles the game's (living_large.cpp g_armsAtRest)
            static bool was = false;
            static int toldR = 0;
            const float rest = cfit::g_armsAtRest.load(std::memory_order_relaxed);
            const bool now = was ? rest > 0.3f : rest > 0.6f;
            if (now != was && toldR < 40) ++toldR, logf("arms: %s (seated %.2f, scenario %d, vehicle %d)", now ? "sitting or lying: the arms' angles and the gestures the game's alone" : "up again: the arms' angles ours", cfit::g_sitNow.load(), int(inScenario(me)), int(PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE));
            was = now;
        }
        static int told = 0;
        if (holds != g_gunUp && told < 40) ++told, logf("gun: %s", holds ? "up: the arms, the back and the hips the game's alone" : "down: ours back over 0.6 s");
        g_gunUp = holds;
    }
    sect("voice lines");  // (0.73.79) the slow parts, for the log
    {   // (0.73.73) The game's voice lines she plays, for Panting and Effort Sound (the user: "we need to look further into the game's audio
        // files for more sounds to choose"). Read only: which line last played for her (a hash), with what she was doing, for the log.
        // The names aren't known; once heard often enough in one state they can be tried as sounds of ours.
        static double look = 0;
        static uint32_t last = 0;
        static int told = 0;
        static std::set<uint32_t> seen;
        if (g_now >= look && told < 120) {
            look = g_now + 0.25;
            const uint32_t h = uint32_t(AUDIO::_GET_LAST_PLAYED_SPEECH_FOR_PED(me));
            if (h && h != last) {
                const bool fresh = seen.insert(h).second;
                const float sp = ENTITY::GET_ENTITY_SPEED(me);
                const char* doing = PED::IS_PED_RAGDOLL(me) ? "falling" : g_now < r.fightUntil ? "in a fight" : winded() ? "out of breath" : eating(me) ? "eating" :
                                    g_now - r.climbEndAt < 2.0 ? "after a climb" : sp > 5.f ? "sprinting" : sp > 2.5f ? "running" : sp > 0.3f ? "walking" : "standing";
                ++told, logf("voice: she said %08X (%s; %s, breath %.0f%%, %.1f m/s; %d lines heard)", h, fresh ? "new" : "again", doing, r.breath, sp, int(seen.size()));
            }
            if (h) last = h;
        }
    }
    // (0.73.59) A fight, looked at always, every 0.4 s: the gun up, a punch, a shot, or anyone near in combat
    // with them; it lasts 8 s (a hurt lasts 10, below). Until now only while catching breath, so every "not in a fight" of the mod (the
    // gestures, the shelf, people's remarks, never stuck) missed most fights.
    sect("fight");  // (0.73.79) the slow parts, for the log
    if (g_now >= r.nextFight || g_now < r.nextFight - 1.0) {
        r.nextFight = g_now + 0.4;
        bool fight = g_gunUp || PED::IS_PED_IN_MELEE_COMBAT(me) || PED::IS_PED_SHOOTING(me);
        if (!fight) forNearby(me, [&](const Ped& e) { return !PED::IS_PED_DEAD_OR_DYING(e, TRUE) && PED::IS_PED_IN_COMBAT(e, me) ? (fight = true) : false; });
        static bool was = false;
        static int told = 0;
        if (fight && !was && g_now >= r.fightUntil && told < 30) ++told, logf("fight: begins (gun %d, melee %d, wanted %d)", int(g_gunUp), int(PED::IS_PED_IN_MELEE_COMBAT(me) != FALSE), wantedNow(me));
        was = fight;
        if (fight) r.fightUntil = std::max(r.fightUntil, g_now + 8.0);
    }

    sect("sweat twins");  // (0.73.79) the slow parts, for the log
    twinsTick(me, dt, on(SWEAT) ? std::max(r.sweat, 0.8f * g_soakNow) : 0.f);
    sect("state");  // (0.73.79) the slow parts, for the log
    const bool dead = PED::IS_PED_DEAD_OR_DYING(me, TRUE) != FALSE;
    const bool foot = PED::IS_PED_ON_FOOT(me) != FALSE;
    const bool swim = PED::IS_PED_SWIMMING(me) != FALSE;
    const bool sprint = foot && TASK::IS_PED_SPRINTING(me);
    const bool run = foot && !sprint && TASK::IS_PED_RUNNING(me);
    const bool vault = foot && PED::IS_PED_VAULTING(me);
    const bool climb = foot && (PED::IS_PED_CLIMBING(me) || vault);
    const bool ladder = foot && PED::_IS_PED_CLIMBING_LADDER(me);
    const bool jump = foot && PED::IS_PED_JUMPING(me);
    // moves that keep the game's own speed: a jump's height and a climb's reach come from the animation, so slowing the legs
    // there (0.28.0 did) leaves the character unable to jump or climb at all
    const bool aloft = ENTITY::IS_ENTITY_IN_AIR(me) != FALSE, limpBody = PED::IS_PED_RAGDOLL(me) != FALSE;  // asked once an update (0.30.8)
    const Vector3 here = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    const bool special = jump || climb || ladder || aloft || limpBody || TASK::IS_PED_GETTING_UP(me);
    const float speed = ENTITY::GET_ENTITY_SPEED(me);
    // rest spots: sitting on a bench or chair (a scenario), still
    bool pedalling = false;
    if (!foot && PED::IS_PED_ON_ANY_BIKE(me) && speed > 1.f && !g_bikeKeys.empty()) {
        const uint64_t m = modelOf(PED::GET_VEHICLE_PED_IS_USING(me, FALSE));
        pedalling = std::find(g_bikeKeys.begin(), g_bikeKeys.end(), m) != g_bikeKeys.end();
    }
    r.sitting = on(REST) && ((foot && !sprint && !run && speed < 0.5f && (PED::IS_PED_USING_ANY_SCENARIO(me, FALSE) || TASK::IS_PED_ACTIVE_IN_SCENARIO(me, FALSE))) ||
                             (!foot && !swim && !pedalling && PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)));
    cfit::g_chinWho.store(who, std::memory_order_relaxed);
    if (dead) {
        capsuleOff(me);
        r.breath = 0, r.windedUntil = 0, r.limpUntil = 0, r.limpShow = 0, r.limpHold = -1, r.strainUntil = 0, r.heatLoad = 0, r.recovering = false, r.climbing = false;
        r.lastHp = -1, r.inAir = false, r.haveZ = false;
        r.posture = r.waddle = 0, r.seated = -1, cfit::g_chestAmt.store(0.f), cfit::g_breathAmt.store(0.f), cfit::g_waddle.store(0.f), cfit::g_posture.store(0.f), cfit::g_onSpot.store(0.f), cfit::g_tiredStand.store(0.f);
        r.leanSide = r.leanFwd = r.leanTo = 0, cfit::g_easeLag.store(0.f), cfit::g_leanSide.store(0.f), cfit::g_leanFwd.store(0.f);
        r.turnAt = -1, cfit::g_wayIn.store(false);
        return;
    }

    // the clock: some hours in one go are a sleep. In scenes too (0.37.0): the game's nights are scenes, and were missed
    static int hour = 12;
    static double hourAt = 0;
    if (g_now >= hourAt) {
        const int h = CLOCK::GET_CLOCK_HOURS(), gone = (h - hour + 24) % 24;
        if (hourAt > 0 && g_now - hourAt < 5.0 && gone >= 3 && gone < 16 && !life::quiet()) slept(who, gone), g_tired[0] = g_tired[1] = Tired{}, logf("effects: %d hours in one go: rested, nothing sore", gone);
        hour = h, hourAt = g_now + 1.0;
    }

    // a scene: the body is the game's alone until it is over (0.34.1). Only breath comes back, and the lean goes out of the pose softly.
    sect("scene");  // (0.73.79) the slow parts, for the log
    if (g_scene) {
        if (r.rateSet) ourPace(me, 1.0f), r.rateSet = false;
        if (r.blendSet) letGoTop(r, me, "a scene");
        if (r.gaitSet) ourHurtWalk(me, FALSE, 0.f), r.gaitSet = false;
        if (r.drunkSet) swayOff(me), r.drunkSet = false;
        r.rate = 1.f, r.hitch = 1.f, r.act = 0, r.actFree = false, r.climbing = false;
        r.catchState = 0, r.turnAt = -1, r.stillSince = -1, r.limpHold = -1;  // (their tasks are the scene's now: not cleared)
        g_crouched = false;
        r.leisure = r.atWall = r.wallTired = false;
        r.lastHp = -1, r.inAir = false, r.haveZ = false, r.seated = -1, r.pushedLast = false, r.sitting = false;
        r.breath = std::max(0.f, r.breath - 100.f / std::max(1.f, g_cfg.restMax) * dt);
        const float slow = std::exp(-dt / 0.5f);
        for (float& x : g_move.rock) x *= slow;
        for (float& x : g_move.rockV) x = 0;
        for (float& x : g_move.mass) x *= slow;
        for (float& x : g_move.massV) x = 0;
        g_move.stance *= slow, cfit::g_rockSide.store(g_move.rockSide()), cfit::g_rockFwd.store(g_move.rockAhead()), cfit::g_stance.store(g_move.stance);
        g_move.ahead *= slow, g_move.side *= slow, g_mood.ahead *= slow, g_hands.ahead *= slow, g_hands.tilt *= slow, g_hands.yaw *= slow, g_hands.down *= slow;  // (0.37.0: these were dropped at once, a small jolt)
        turnTick(0.f, dt), cfit::g_doorTuck.store(0.f);
        worldOver();
        capsuleOff(me);
        r.leanTo *= slow, r.leanSide *= slow, r.leanFwd *= slow, r.waddle *= slow;  // (the posture stays: it goes by itself when the body lies down)
        cfit::g_leanSide.store(r.leanSide + g_move.side + g_hands.tilt), cfit::g_leanFwd.store(r.leanFwd + g_move.ahead + g_mood.ahead + g_hands.ahead), cfit::g_posture.store(r.posture), cfit::g_waddle.store(r.waddle);
        cfit::g_easeLag.store(0.f), cfit::g_wayIn.store(false);
        for (auto& g : cfit::g_gesture) g.store(0);
        cfit::g_gazeYaw.store(g_hands.yaw), cfit::g_gazeDown.store(g_hands.down), g_hands.what = 0, g_squeeze.wasIn = !foot;
        return;
    }

    // heat: the middle of the day, out of the water
    sect("heat and shade");  // (0.73.79) the slow parts, for the log
    r.hot = on(HEAT) && deb > 0 && !swim && (g_cfg.heatFrom <= g_cfg.heatTo ? hour >= g_cfg.heatFrom && hour < g_cfg.heatTo : hour >= g_cfg.heatFrom || hour < g_cfg.heatTo);
    // (0.73.73) shown: the user, "I can't be sure if I saw this working". The heat tile says she cools in the shade, a line says so the
    // first time in a while, and the log counts it.
    r.shaded = false;
    if (r.hot && g_shadeOn && inShade(me, here, hour)) r.hot = false, r.shaded = true;
    // (0.73.79) Midday Heat ("needs some refinement"): no heat in the rain (the game's rain level, seams.inc), nor in a car with a roof over
    // her (a bike still counts; a boat counts as a car: this SDK has no boat check). Shown as the shade is: it cools her.
    if (r.hot && ((g_rainNow > 0.15f && !g_insideNow) || (!foot && PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) && !PED::IS_PED_ON_ANY_BIKE(me)))) {
        static int toldC = 0;
        if (toldC < 10) ++toldC, logf("heat: %s: no midday heat", g_rainNow > 0.15f ? "it rains" : "in a car");
        r.hot = false, r.shaded = true;
    }
    {
        static bool was = false;
        static double saidAt = -1e9;
        if (r.shaded) actedFor("Shade Cools", dt);
        if (r.shaded && !was) {
            static int told = 0;
            if (told++ < 20) logf("heat: in the shade at %d h: the midday heat doesn't count here", hour);
            if (on(NOTICES) && g_now - saidAt > 300.0) saidAt = g_now, newsf(news::TOAST, "Living Large: %s cools off in the shade", whoName(who));
        }
        was = r.shaded;
    }
    sect("stamina sync");  // (0.73.79) the slow parts, for the log
    const float heatMul = r.hot ? 1.f + g_cfg.heat * std::min(1.f, deb) : 1.f;

    // The game's stamina (guide names): read every frame, and trusted once it has been seen full, as at rest. A reading that
    // never fills (no such native, another meaning) is never used, so it can't hold the character at a walk.
    r.gameSt = PED::_GET_PED_STAMINA(me), r.gameMax = PED::_GET_PED_MAX_STAMINA(me);
    const bool readable = std::isfinite(r.gameSt) && std::isfinite(r.gameMax) && r.gameMax > 1.f && r.gameMax < 100000.f && r.gameSt >= -0.5f &&
                          r.gameSt <= r.gameMax + 0.5f;
    if (readable && !r.staminaTrusted && r.gameSt >= 0.9f * r.gameMax) {
        r.staminaTrusted = true;
        logf("effects: the game's stamina reads %.0f of %.0f: breath and stamina are kept as one meter", r.gameSt, r.gameMax);
    }
    const bool sync = on(STAMINA) && deb > 0 && readable && r.staminaTrusted;
    const float gameUsed = sync ? std::min(100.f, std::max(0.f, 100.f * (1.f - r.gameSt / r.gameMax))) : 0.f;
    if (sync && r.pushedLast) {  // last frame's push should have brought the stamina down most of the way
        if (gameUsed < r.usedBeforePush + 0.5f * (r.pushTarget - r.usedBeforePush)) {
            if (++r.pushBad >= 3 && r.pushing) {
                r.pushing = false;
                logAlways("effects: the game's stamina can't be lowered here (%.0f%% used, breath %.0f%%): breath alone stops sprinting", gameUsed, r.breath);
            }
        } else r.pushBad = 0;
    }
    r.pushedLast = false;

    // The weight in every movement (move.inc, 0.36.0).
    sect("movement (wear, sore, stairs)");  // (0.73.79) the slow parts, for the log
    Move& mv = g_move;
    {
        Now n;
        n.t = g_now, n.dt = dt, n.part = partOf(s), n.deb = on(MOVE) ? deb : 0.f;
        n.at[0] = here.x, n.at[1] = here.y, n.at[2] = here.z;
        const Vector3 fw = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
        n.fwd[0] = fw.x, n.fwd[1] = fw.y;
        n.foot = foot, n.special = special, n.swim = swim, n.run = run, n.sprint = sprint, n.aims = PLAYER::IS_PLAYER_FREE_AIMING(player) != FALSE, n.climbs = climb || ladder;
        {   // the game's own word that they are on a seat, five times a second
            static double look = 0, since = -1;
            static uint32_t type = 0;
            static int told = 0;
            if (g_now >= look) {
                look = g_now + 0.2;
                const uint32_t t = foot && !swim && TASK::PED_HAS_USE_SCENARIO_TASK(me) ? uint32_t(TASK::_GET_SCENARIO_POINT_TYPE_PED_IS_USING(me)) : 0u, is = t && isSeat(t) ? t : 0u;
                if (is != type) type = is, since = is ? g_now : -1;
                cfit::g_seatPose.store(is != 0, std::memory_order_relaxed);
            }
            if (since > 0 && g_now - since > 5.0) {
                since = -1;
                if (told++ < 30) logf("seat: the game's idle %08X: hips at %.2f of the legs, the thighs say %.2f, seated %.2f, item in use %d", type, cfit::g_hipsLow.load(), cfit::g_sitPose.load(), cfit::g_sitNow.load(), int(TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) != FALSE));
            }
        }
        {   // (0.73.57) crouched: the game's own stance, the one she is in or one asked for (cfit::stanceOf, crouch.inc). A crouch is not a seat.
            // Up to 0.73.56 the mod guessed it from bent thighs and two rays down (IS_PED_DUCKING doesn't answer for a crouch in this build):
            // the guess missed crouches over a floor with something below it and held "low" for a second after, so what it guarded still
            // acted on her while she was crouched. (Sitting on bare ground was taken for a crouch by it too; now it counts as sitting.)
            int st = 0, asked = 0;
            const bool read = cfit::stanceOf(me, st, asked);
            // (1 is the crouch. 2 is taken with it: the game's own stance native, game+4BE0420, sets and clears the same body bit for 1 and 2 alike)
            const auto low = [](int k) { return k == 1 || k == 2; };
            // and cover, where the game says so: a scenario or a cleared task would take her out of it as well
            const bool cover = foot && !swim && (PED::IS_PED_GOING_INTO_COVER(me) || PED::IS_PED_AIMING_FROM_COVER(me));
            const bool was = g_crouched;
            g_crouched = foot && !swim && ((read && (low(st) || low(asked))) || cover);
            static int told = 0;
            static bool saidUnread = false;
            if (!read && foot && !saidUnread) saidUnread = true, logAlways("stance: can't be read here: nothing of ours treats her as crouched");
            if (was != g_crouched && told++ < 80)
                logf("stance: %s (the game's %d, asked %d%s; %.1f m/s, run key %d, stick %d, gun %d, aiming %d, the game's combat stance %d; ours: pace %.2f, top speed %s, hurt walk %d, sway %d)",
                     g_crouched ? "crouched" : "up again", st, asked, cover ? ", in cover" : "", speed, int(runPressed()), int(stickPushed()), int(WEAPON::IS_PED_ARMED(me, 7) != FALSE),
                     int(PLAYER::IS_PLAYER_FREE_AIMING(player) != FALSE), int(PED::IS_PED_USING_ACTION_MODE(me) != FALSE), r.rate, r.blendSet ? "held" : "free", int(r.gaitSet), int(r.drunkSet));
        }
        n.sit = g_crouched ? 0.f : cfit::g_sitNow.load(std::memory_order_relaxed);
        n.rests = r.sitting || (!foot && !swim) || n.sit > 0.6f || (r.catchState == 2 && r.catchLow);
        n.ride = !foot && !swim;
        n.hot = r.hot || std::max(r.sweat, g_soakNow) > 40.f;  // (0.72.0: or soaked)
        n.gap = cfit::g_footGap.load(std::memory_order_relaxed), n.gapOk = cfit::clockNow() - double(cfit::g_footAt.load(std::memory_order_relaxed)) * 1e-6 < 0.3;
        {   // (0.50.5) a foot that really came down since the last update
            static int64_t lands = 0;
            const int64_t l = cfit::g_lands.load(std::memory_order_relaxed);
            n.landed = l != lands ? (l & 1 ? 1 : -1) : 0, lands = l;
        }
        n.cover = g_crouched;
        n.full = life::weighs() ? life::fullness(who) : 0.f;
        Tired& w = g_tired[who == JASON ? 0 : 1];
        const bool hic = g_now < mv.hicUntil;
        // (0.73.56) "had them for this meal" is kept here, per character: g_move starts over each time the mod lets go and takes
        // them back (Enabled, the profile, a scene, a switch), and with the stomach still full the hiccups began again every time.
        // The user: "If the mod is disabled during the food coma, the hiccups keep going on forever"
        static bool hicHad[2] = {};
        mv.hicDone = hicHad[who == JASON ? 0 : 1];
        mv.step(n, w, rnd01());
        hicHad[who == JASON ? 0 : 1] = mv.hicDone;
        cfit::g_rockSide.store(mv.rockSide(), std::memory_order_relaxed), cfit::g_rockFwd.store(mv.rockAhead() + g_quakeTilt, std::memory_order_relaxed), cfit::g_stance.store(mv.stance, std::memory_order_relaxed);
        {   // for the log, every half minute: how far it all went
            static float most[2] = {}, up = 0, down = 0, wide = 0;
            static double next = 0;
            static int lines = 0;
            most[0] = std::max(most[0], std::fabs(mv.rockAhead())), most[1] = std::max(most[1], std::fabs(mv.rockSide())), up = std::max(up, mv.slope), down = std::min(down, mv.slope), wide = std::max(wide, cfit::g_seatWide.exchange(0.f));
            if (g_now >= next) {
                if (lines < 60 && most[0] + most[1] + wide > 0.02f)
                    ++lines, logf("movement: rocked %.0f deg ahead or back, %.0f to the side; slope %.0f%% up, %.0f%% down; spread on a seat %.2f; feet %.0f%%, thighs %.0f%%, legs %.1f deg apart", most[0] * 57.3f, most[1] * 57.3f, up * 100.f, -down * 100.f, wide, w.sore, w.chafe, mv.stance * 57.3f);
                next = g_now + 30.0, most[0] = most[1] = up = down = wide = 0;
            }
        }
        slapTick(mv, n.part, foot && !special && !swim, run, sprint);
        {   // (0.73.0) what of this acted, for the log
            static int claps = 0;
            const int now = g_slapsPlayed.load(std::memory_order_relaxed);
            acted("Skin Sounds", now - claps), claps = now;
            if (mv.knock > 0 && g_stepKnock > 0 && g_ripple > 0) acted("Heavy Steps");
            if (mv.pad > 8) acted("Step Rumble");
            if (mv.sound) acted("Getting Up");
            if (mv.sound && g_effortSound > 0) acted("Effort Sound");
            if (mv.carry > 0.01f) actedFor("Full Belly Weight", dt);
            if (g_momentum > 0 && std::fabs(mv.rockAhead()) + std::fabs(mv.rockSide()) > 0.017f) actedFor("Momentum", dt);
            if (foot && !swim && speed > 0.3f && deb > 0) {
                if (g_soreBy > 0 && w.sore > 30.f) actedFor("Sore Feet and Back", dt);
                if (g_chafeBy > 0 && w.chafe > 15.f && n.part >= 0.15f) actedFor("Chafing", dt);
            }
            if (g_stairs > 0 && foot && std::fabs(mv.slope) > 0.08f && speed > 0.3f && deb > 0) actedFor("Stairs and Slopes", dt);
        }
        if (mv.knock > 0) shake(0, 0, -1.f, mv.knock);
        if (mv.knockUp > 0) shake(0, 0.3f, 1.f, mv.knockUp);
        if (mv.sat && n.part > 0) shake(0, 0, -1.f, 0.8f * (0.35f + 0.65f * n.part) * g_settle / 100.f);
        if (mv.pad > 8) PAD::SET_CONTROL_SHAKE(0, 70, mv.pad);
        if (mv.cost > 0 && on(STAMINA) && r.breath < 85.f) r.breath = std::min(85.f, r.breath + mv.cost);
        if (mv.sound && g_effortSound > 0) AUDIO::PLAY_PAIN(me, g_effortSound, 0.f, FALSE, FALSE);
        if (mv.say && on(NOTICES)) newsf(news::TOAST, "Living Large: %s", mv.say);
        if (mv.say) logf("effects: %s (feet and back %.0f%%, thighs %.0f%%)", mv.say, w.sore, w.chafe);
        if (!hic && g_now < mv.hicUntil) logf("effects: ate too much: hiccups for a while"), acted("Hiccups");
        static int told = 0;
        if (mv.sound && told++ < 20) logf("effects: a heave: up again, or over something");
        static bool wasSit = false;
        static int sits = 0;
        if (mv.seated != wasSit) { wasSit = mv.seated; if (sits++ < 30) logf("effects: %s by the body itself", wasSit ? "seated" : "standing"); }
        cfit::g_lapAmt.store(n.part > 0 ? g_lap / 100.f : 0.f, std::memory_order_relaxed), cfit::g_giveAmt.store(n.part > 0 ? (0.4f + 0.6f * n.part) * g_give / 100.f : 0.f, std::memory_order_relaxed);
        {
            const float on = n.part > 0 ? 0.01f : 0.f;
            cfit::g_sideAmt.store(on * g_bySides, std::memory_order_relaxed), cfit::g_foreAmt.store(on * g_byFore, std::memory_order_relaxed), cfit::g_chestOn.store(on * g_byChest, std::memory_order_relaxed), cfit::g_armChest.store(on * g_byArms, std::memory_order_relaxed), cfit::g_legsAmt.store(on * g_byLegs, std::memory_order_relaxed), cfit::g_wallAmt.store(on * g_byWall, std::memory_order_relaxed);
            cfit::g_backAmt.store(on * g_byBack, std::memory_order_relaxed), cfit::g_lieAmt.store((foot && !swim && !climb && !ladder && !aloft && !limpBody) || (limpBody && speed < 2.f) ? on * g_byLie : 0.f, std::memory_order_relaxed), cfit::g_curve.store(g_byCurve * 0.01f, std::memory_order_relaxed), cfit::g_bounce.store(g_byBounce * 0.01f, std::memory_order_relaxed), cfit::g_fallFeet.store(foot && !limpBody, std::memory_order_relaxed), cfit::g_fallAmt.store(swim ? 0.f : on * g_byFall, std::memory_order_relaxed), cfit::g_wheelAmt.store(on * g_byWheel, std::memory_order_relaxed);
            cfit::g_peopleAmt.store(on * g_byPeople, std::memory_order_relaxed), cfit::g_foldAmt.store(special || swim ? 0.f : on * g_byFold, std::memory_order_relaxed);
            const int64_t nowUs = int64_t(cfit::clockNow() * 1e6);
            {   // the seat: four times a second
                static double next = 0;
                if (g_now >= next) {
                    next = g_now + 0.25;
                    int kind = 0;
                    if (on > 0 && !foot && !swim && n.sit > 0.4f && !PED::IS_PED_ON_ANY_BIKE(me)) {
                        const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
                        if (alive(v)) kind = VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1) == me ? 2 : 1;
                    }
                    cfit::g_rideKind.store(kind, std::memory_order_relaxed);
                }
            }
            if (on > 0 && g_byBack > 0 && foot && !special && !swim && speed < 1.2f) {  // behind and beside, one ray at a time, ten a second
                static double next = 0;
                static int turn = 0;
                const float fl = std::sqrt(fw.x * fw.x + fw.y * fw.y);
                if (g_now >= next && fl > 0.1f) {
                    next = g_now + 0.1, turn = (turn + 1) % 4;
                    const int i = turn == 3 ? 0 : turn;  // (what is behind matters most)
                    const float fx = fw.x / fl, fy = fw.y / fl, dx = i == 0 ? -fx : i == 1 ? -fy : fy, dy = i == 0 ? -fy : i == 1 ? fx : -fx, z = here.z + std::min(0.3f, std::max(-0.8f, cfit::g_pelvisUp.load(std::memory_order_relaxed))) + (n.sit > 0.5f ? 0.14f : 0.f);
                    float p[3], nn[3], gap = 9.f;
                    if (ray(vec3(here.x, here.y, z), vec3(here.x + dx * 0.65f, here.y + dy * 0.65f, z), me, p, nn) && -(nn[0] * dx + nn[1] * dy) > 0.5f) {
                        const float d = std::sqrt((p[0] - here.x) * (p[0] - here.x) + (p[1] - here.y) * (p[1] - here.y));
                        if (d > 0.08f) gap = d;
                    }
                    cfit::g_sideGap[i].store(gap, std::memory_order_relaxed), cfit::g_sideSeen[i].store(nowUs, std::memory_order_relaxed);
                }
            }
            if (on > 0 && g_byPeople > 0 && foot && !special && !swim) {  // the two nearest: looked for five times a second, followed fifteen
                static double find = 0, follow = 0;
                static Ped two[2];
                if (g_now >= find) {
                    find = g_now + 0.2, two[0] = two[1] = Ped{};
                    float d0 = 1.5f * 1.5f, d1 = d0;
                    forNearby(me, [&](const Ped& e) {
                        const Vector3 c = ENTITY::GET_ENTITY_COORDS(e, FALSE);
                        const float d = (c.x - here.x) * (c.x - here.x) + (c.y - here.y) * (c.y - here.y);
                        if (std::fabs(c.z - here.z) > 0.6f || !(d < d1)) return false;
                        if (PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE) || PED::IS_PED_DEAD_OR_DYING(e, TRUE)) return false;
                        if (d < d0) two[1] = two[0], d1 = d0, two[0] = e, d0 = d;
                        else two[1] = e, d1 = d;
                        return false;
                    });
                }
                if (g_now >= follow) {
                    follow = g_now + 0.066;
                    const float fl = std::max(0.1f, std::sqrt(fw.x * fw.x + fw.y * fw.y)), fx = fw.x / fl, fy = fw.y / fl;
                    for (int i = 0; i < 2; ++i) {
                        float x = 9.f, y = 9.f;
                        if (alive(two[i])) { const Vector3 c = ENTITY::GET_ENTITY_COORDS(two[i], FALSE); const float dx = c.x - here.x, dy = c.y - here.y; x = dx * fy - dy * fx, y = dx * fx + dy * fy; }
                        cfit::g_who[i][0].store(x, std::memory_order_relaxed), cfit::g_who[i][1].store(y, std::memory_order_relaxed);
                    }
                    cfit::g_whoSeen.store(nowUs, std::memory_order_relaxed);
                }
            }
            static double look = 0;
            if (on > 0 && g_byWall > 0 && foot && !special && !swim && speed < 3.5f && g_now >= look) {  // what is straight ahead, 15 times a second: one ray, and two more where it finds something
                look = g_now + 0.066;
                const float fl = std::sqrt(fw.x * fw.x + fw.y * fw.y);
                float gap[3] = {9.f, 9.f, 9.f};
                auto see = [&](int i) {
                    const float z = here.z + cfit::Press::kWallUp[i];
                    float p[3], nn[3];
                    if (!ray(vec3(here.x, here.y, z), vec3(here.x + fw.x / fl * 0.80f, here.y + fw.y / fl * 0.80f, z), me, p, nn)) return false;
                    const float into = -(nn[0] * fw.x + nn[1] * fw.y) / fl;
                    if (into < 0.5f) return false;  // (along it, or from behind)
                    const float d = std::sqrt((p[0] - here.x) * (p[0] - here.x) + (p[1] - here.y) * (p[1] - here.y));
                    if (d > 0.08f) gap[i] = d;
                    return true;
                };
                if (fl > 0.1f && !WEAPON::IS_PED_ARMED(me, 7) && !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) && !TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) && (see(1) | see(0))) see(2);
                if (std::min(gap[0], gap[1]) < 0.75f) {
                    g_capSeen = g_now;
                    static double say = 0;
                    static float least[2] = {9.f, 9.f};
                    static int lines = 0;
                    float& l = least[g_capIs > 0 && g_capIs < 0.27f];
                    l = std::min(l, std::min(gap[0], gap[1]));
                    if (g_now >= say && lines < 40) ++lines, say = g_now + 8.0, logf("walls: nearest so far %.0f mm with the game's radius, %.0f mm with ours (now %.2f)", least[0] * 1000.f, least[1] * 1000.f, g_capIs), least[0] = least[1] = 9.f;
                }
                for (int i = 0; i < 3; ++i) cfit::g_wallGap3[i].store(gap[i], std::memory_order_relaxed);
                cfit::g_wallSeen.store(int64_t(cfit::clockNow() * 1e6), std::memory_order_relaxed);
            }
        }
        {
            static double next = 0;
            static int said = 0;
            if (g_now >= next) {
                next = g_now + 6.0;
                const float lap = cfit::g_lapMost.exchange(0.f), give = cfit::g_giveMost.exchange(0.f);
                const float m4[4] = {cfit::g_pressMost[0].exchange(0.f), cfit::g_pressMost[1].exchange(0.f), cfit::g_pressMost[2].exchange(0.f), cfit::g_pressMost[3].exchange(0.f)};
                static int said2 = 0, saidArm = 0;
                const float ac = cfit::g_armChestMost.exchange(0.f);
                {   // (0.73.74) Arms Into the Belly
                    static int saidFore = 0;
                    const float fu = cfit::g_foreMost[0].exchange(0.f), ff = cfit::g_foreMost[1].exchange(0.f);
                    if ((fu > 0.010f || ff > 0.010f) && saidFore++ < 40) logf("press: into the belly: the upper arm %.0f mm, the forearm %.0f mm (gun %s)", fu * 1000.f, ff * 1000.f, g_gunUp ? "up" : "down");
                    if (fu > 0.002f || ff > 0.002f) acted("Arms Into the Belly");
                }
                if (ac > 0.010f && saidArm++ < 40) logf("press: an arm pressed the chest %.0f mm aside", ac * 1000.f);
                if (m4[0] + m4[1] + m4[2] + m4[3] > 0.006f && said2++ < 80) logf("press: an arm %.0f mm into the side, breasts lifted %.0f mm, thighs pressed out %.0f mm, something ahead pressed the belly in %.0f mm", m4[0] * 1000.f, m4[1] * 1000.f, m4[2] * 1000.f, m4[3] * 1000.f);
                float m6[6], all6 = 0;
                for (int i = 0; i < 6; ++i) m6[i] = 1000.f * cfit::g_pressMore[i].exchange(0.f), all6 += m6[i];
                static int saidFall = 0;
                float fallSeen = 0;
                if (const float f0 = cfit::g_fallMost[0].exchange(0.f), f1 = cfit::g_fallMost[1].exchange(0.f); (fallSeen = f0 + f1) > 0.012f && saidFall++ < 60) logf("press: gravity took the belly %.0f mm, the breasts %.0f mm%s", f0 * 1000.f, f1 * 1000.f, limpBody ? " (a tumble)" : "");
                const float fGap = cfit::g_frontGap.exchange(9.f);
                static int said3 = 0, said4 = 0;
                if (all6 > 6.f && said3++ < 80) logf("press: seat or wall behind %.0f mm, beside %.0f mm, ground under them %.0f mm, steering wheel %.0f mm, people %.0f mm, crease %.0f mm", m6[0], m6[1], m6[2], m6[3], m6[4], m6[5]);
                if (fGap < 1.f && said4++ < 40) logf("press: something ahead at %.0f mm, the belly reaches %.0f mm, pressed in %.0f mm", fGap * 1000.f, cfit::g_frontReach.load() * 1000.f, m4[3] * 1000.f);
                {   // (0.73.0) for the activity count: these are known only as the most of each 6 s, so a window with any of it counts as 6 s
                    auto win = [](const char* row, bool any) { if (any) actedFor(row, 6.f); };
                    win("Belly on the Lap", lap > 0.002f), win("Soft Touch", give > 0.002f), win("Arms at the Sides", m4[0] > 0.002f), win("Chest on the Belly", m4[1] > 0.002f);
                    win("Thighs Together", m4[2] > 0.002f), win("Belly Against Things", m4[3] > 0.002f), win("Arms Against the Chest", ac > 0.002f);
                    win("Seats and Walls Behind", m6[0] + m6[1] > 2.f), win("Lying Down", m6[2] > 2.f), win("Belly on the Wheel", m6[3] > 2.f), win("Brushing Past People", m6[4] > 2.f), win("Belly Folds", m6[5] > 2.f);
                    win("Falls with Gravity", fallSeen > 0.004f);
                }
                if ((lap > 0.002f || give > 0.002f) && said++ < 60) logf("press: belly lifted %.0f mm off the thighs, flesh gave way %.0f mm under a hand", lap * 1000.f, give * 1000.f);
            }
        }
        cfit::g_hangAmt.store(n.part > 0 ? g_softArms / 100.f : 0.f, std::memory_order_relaxed);
        if (g_byBounce > 0 && cfit::g_swingSeen.exchange(0.f, std::memory_order_relaxed) > 0.004f) actedFor("Bounce", dt);  // (0.73.0: the belly swung 4 mm or more)
        if (n.part > 0 && g_settle > 0 && cfit::g_sitNow.load(std::memory_order_relaxed) > 0.6f) actedFor("Soft Sitting", dt);
        if (g_capIs > 0) actedFor("Belly Reaches Walls", dt);
        if (n.part > 0 && cfit::g_bellyType[who == JASON ? 0 : 1].load(std::memory_order_relaxed) != 0) actedFor(who == JASON ? "Jason: Belly Type" : "Lucia: Belly Type", dt);
        capsuleTick(me, n.part > 0 && foot && !special && !swim && !g_crouched && speed < 2.4f && !inScenario(me) && !PED::IS_PED_IN_MELEE_COMBAT(me), g_byWall / 100.f, dt);
        {
            const bool busy = PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) || TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE), seated = n.sit > 0.4f;
            deskTick(me, here, fw, n.part > 0 && g_byChest > 0 && foot && !special && !swim && speed < 1.8f && !n.aims && !g_crouched && !WEAPON::IS_PED_ARMED(me, 7) && (seated || !busy), seated, busy);
        }
        moodTick(me, who, s, dt, here, foot, special || n.aims, swim, sprint || run, speed);
        sneakTick(me, here, dt, foot, swim, special, speed, s);
        cfit::g_sitAmt.store(n.part > 0 ? std::min(1.35f, 0.55f * (0.35f + 0.65f * n.part) * g_settle / 100.f) : 0.f, std::memory_order_relaxed), cfit::g_fullFirm.store(std::min(2.f, mv.carry + g_mood.firm), std::memory_order_relaxed);
    }

    // Breath, one meter with the game's stamina: sprinting, swimming, ladders, jumps and climbs use it, rest brings it back.
    // Empty: no sprinting (running is fine) until it is back under recover_to, and from winded_from on a walk for a while first.
    sect("stamina");  // (0.73.79) the slow parts, for the log
    if (on(STAMINA) && deb > 0) {
        const float k = std::min(1.f, deb);
        const float sprintFor = g_cfg.sprintChubby / (1.f + deb * (g_cfg.sprintChubby / g_cfg.sprintMax - 1.f));
        const float up = 100.f / std::max(1.f, sprintFor);
        float rise = 0;
        if (sprint) rise = up;
        else if (run) rise = up * 0.3f;
        else if (swim && on(SWIM)) rise = up * 0.6f;
        else if (ladder && on(CLIMB)) rise = up * g_cfg.ladderCost;
        if (foot && mv.breathUp > 0.08f && !r.recovering && !winded()) rise += up * mv.breathUp;  // (stairs never keep them from getting breath back)
        if (jump && !r.wasJump && on(CLIMB)) r.breath += g_cfg.jumpCost * deb;
        if (climb && !r.wasClimb && on(CLIMB)) r.breath += g_cfg.climbCost * deb;
        if (rise > 0) r.breath += rise * heatMul * g_mood.breathUse * dt;
        else if (!climb && !jump) r.breath -= 100.f / lerpf(g_cfg.restChubby, g_cfg.restMax, k) * dt * g_mood.breathBack * perk::breathBy(g_now) * (winded() ? 1.5f : 1.f) * (r.sitting ? 1.f + (g_cfg.restSit - 1.f) * (1.f - g_squeeze.restLess) : r.catchState == 2 ? std::min(1.5f, g_cfg.restSit) : 1.f);
        r.breath = std::min(100.f, std::max(0.f, r.breath));
        if (sync) {
            if (gameUsed > r.breath + 2.f && (r.sitting || r.catchState == 2) && r.pushing)  // resting: the game's stamina comes back with breath
                PED::_CHANGE_PED_STAMINA(me, (gameUsed - r.breath) / 100.f * r.gameMax);
            else if (gameUsed > r.breath) r.breath = gameUsed;  // the game's own drain counts as much
            else if (r.pushing && r.breath - gameUsed > 2.f) {  // (0.71.6) kept in step again, as before 0.69.3
                PED::_CHANGE_PED_STAMINA(me, -(r.breath - gameUsed) / 100.f * r.gameMax);
                r.pushedLast = true, r.usedBeforePush = gameUsed, r.pushTarget = r.breath;
            }
        }
        if (r.breath >= 99.5f && !r.recovering) {
            r.recovering = true;
            float secs = 0;
            if (s >= g_cfg.windedFrom) {
                const float span = float(kStages - 1 - g_cfg.windedFrom);
                const float t = span > 0 ? float(s - g_cfg.windedFrom) / span : 1.f;
                secs = lerpf(g_cfg.windedMin, g_cfg.windedMax, t) * std::min(1.f, deb / std::max(0.01f, partOfMax(s)));
                if (secs > 0.2f) r.windedUntil = g_now + secs;
            }
            logf("effects: out of breath (game stamina %s): walk %.1f s, then no sprint until %.0f%%", sync ? "with it" : "not used", secs, g_cfg.recoverTo);
            acted("Stamina and Breath");
        }
        if (r.recovering && g_now >= r.windedUntil && r.breath <= g_cfg.recoverTo) r.recovering = false;
        if (sprint && g_now >= r.nextLog) {
            r.nextLog = g_now + 3.0;
            logf("effects: sprinting: breath %.0f%% used, game stamina %.0f/%.0f (%s)", r.breath, r.gameSt, r.gameMax,
                 sync ? (r.pushing ? "kept in step" : "read only") : (readable ? "not seen full yet" : "unreadable"));
        }
    } else {
        r.breath = 0, r.windedUntil = 0, r.recovering = false;
    }
    r.wasJump = jump, r.wasClimb = climb;

    // tall walls: a climb (not a vault) that lifts the character past the stage's height is given up; fences and low ledges
    // (vaults, and climbs that stay under it) always work
    {
        const float z = here.z;
        // (0.73.63) Not one climb was ever given up (0.73.62's logs): this build of the game says "vaulting" through wall climbs as well, and
        // only a climb that wasn't a vault was measured. Now every climb or vault is measured by how high it lifts her: a fence stays under
        // the limit by itself. Never stuck: a second go at the same wall within 30 s gets up (it costs breath), and never in a fight or wanted.
        const bool tall = climb;
        if (tall && !r.climbing) r.climbing = true, r.climbFromZ = z, r.climbTop = z;
        else if (tall) r.climbTop = std::max(r.climbTop, z);
        else if (r.climbing) {
            r.climbing = false, r.climbEndAt = g_now;
            static int told = 0;
            if (told < 30 && r.climbTop - r.climbFromZ > 0.5f) ++told, logf("effects: a climb lifted her %.1f m", r.climbTop - r.climbFromZ);
        }
        const float full = partOfMax(s) * strengthK(who);
        const bool again = g_now - r.climbCutAt < 30.0 && std::fabs(here.x - r.cutX) < 3.f && std::fabs(here.y - r.cutY) < 3.f;
        const bool pressedNow = g_now < r.fightUntil || wantedNow(me) > 0;
        if (r.climbing && (again || pressedNow) && g_now - r.climbCutAt > 1.0 && !r.letUp) {
            r.letUp = true;
            if (on(STAMINA)) r.breath = std::min(100.f, r.breath + 25.f * deb);
            logf("never stuck: the wall is let go up (%s)", again ? "a second go" : g_now < r.fightUntil ? "in a fight" : "wanted");
        }
        if (!r.climbing) r.letUp = false;
        if (r.climbing && !r.letUp && on(CLIMB) && g_tallOut && s >= g_cfg.climbLimitFrom && full > 0) {
            const float span = float(kStages - 1 - g_cfg.climbLimitFrom);
            const float t = span > 0 ? float(s - g_cfg.climbLimitFrom) / span : 1.f;
            const float eased = 1.f - std::min(1.f, deb / full);  // muscle and Second Wind: up to 1.5 m more
            const float limit = lerpf(g_cfg.climbHigh, g_cfg.climbMax, t) + 1.5f * eased;
            if (z - r.climbFromZ > limit) {
                if (g_now - r.climbCutAt > 1.0) {
                    ourClearTasks(me, FALSE, FALSE);
                    r.climbCutAt = g_now, r.cutX = here.x, r.cutY = here.y;
                    logf("effects: climb given up at %.1f m (limit %.1f m)", z - r.climbFromZ, limit), acted("Tall Walls Out of Reach");
                    static double toldAt = -100;
                    if (on(NOTICES) && g_now - toldAt > 30) newsf(news::TOAST, "Living Large: too heavy to pull up that high. Try once more to make it"), toldAt = g_now;
                } else if (g_now - r.climbCutAt > 0.4) {
                    ourClearTasksNow(me, FALSE, FALSE);  // still going: at once
                    r.climbCutAt = g_now - 1.0;
                }
            }
        }
    }

    // Second Wind: recent effort adds up, rest lets it fade
    sect("wind, strain, body check");  // (0.73.79) the slow parts, for the log
    if (on(WIND) && deb > 0) {
        if (sprint || (swim && on(SWIM))) r.exert += dt;
        else r.exert = std::max(0.f, r.exert - dt / 6.f);
        if (r.exert >= g_cfg.windAfter && g_now >= r.windReady) {
            r.windUntil = g_now + g_cfg.windFor;
            r.windReady = r.windUntil + g_cfg.windCooldown;
            r.exert = 0;
            r.breath = std::min(r.breath, 40.f);
            if (on(NOTICES)) newsf(news::TOAST, "Living Large: second wind, %.0f s", g_cfg.windFor);
            logf("effects: second wind"), acted("Second Wind");
        }
    }

    // heat strain: running in the midday heat adds up (sprinting twice as fast), rest lets it fade; full: a dizzy spell
    if (on(STRAIN) && r.hot && s >= g_cfg.strainFrom && deb > 0) {
        if (sprint || run) r.heatLoad += dt * (sprint ? 1.f : 0.5f) * std::min(1.5f, deb / std::max(0.01f, partOfMax(s)) * 1.f) * (1.f + 0.5f * std::min(2.f, g_heatTightNow));  // (0.72.0: tight clothes keep the heat in)
        else r.heatLoad = std::max(0.f, r.heatLoad - dt / (r.sitting ? 1.f : 3.f));
        if (r.heatLoad >= g_cfg.strainAfter && g_cfg.strainSecs > 0) {
            r.heatLoad = 0;
            r.strainUntil = g_now + g_cfg.strainSecs;
            r.breath = std::max(r.breath, 80.f);
            if (on(NOTICES)) newsf(news::TOAST, "Living Large: too hot to hurry: a short walk to cool off");
            logf("effects: heat strain: walk %.0f s", g_cfg.strainSecs), acted("Heat Strain");
        }
    } else r.heatLoad = std::max(0.f, r.heatLoad - dt / 3.f);

    // body check: sprinting into people knocks them over, from bodycheck.from on
    if (on(BODYCHECK) && s >= g_cfg.bodyFrom && sprint && speed > 3.f && buf > 0 && g_now >= r.nextBody) {
        r.nextBody = g_now + 0.1;
        r.knocked.erase(std::remove_if(r.knocked.begin(), r.knocked.end(), [](const std::pair<Entity, double>& k) { return g_now - k.second > 3.0; }),
                        r.knocked.end());
        const Vector3 p = here, fw = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
        forNearby(me, [&](const Ped& e) {
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
            const float dx = q.x - p.x, dy = q.y - p.y, d = std::sqrt(dx * dx + dy * dy);
            if (d > 1.0f || d < 0.05f || std::fabs(q.z - p.z) > 1.0f || (dx * fw.x + dy * fw.y) / d < 0.5f) return false;  // (0.67.0: touching, ahead)
            for (auto& k : r.knocked) if (k.first == e) return false;
            if (PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE) || PED::IS_PED_DEAD_OR_DYING(e, TRUE) || PED::IS_PED_RAGDOLL(e) || whoOf(e) >= 0) return false;
            // (0.67.0) The push is a change of speed (scaled by their mass): it was 30 m/s, so people flew off. Now what a heavy
            // body running into somebody passes on: some of the run's speed, never more than bodycheck.shove, and a little up.
            const float f = std::min(g_cfg.bodyShove, std::min(speed, 7.f) * 0.55f * (0.8f + 0.2f * std::min(1.5f, buf)));
            Vector3 push, none;
            push.x = dx / d * f, push.y = dy / d * f, push.z = std::min(0.8f, 0.2f * f);
            ENTITY::APPLY_FORCE_TO_ENTITY(e, 1, push, none, 0, FALSE, TRUE, TRUE, FALSE, TRUE);
            r.knocked.push_back({e, g_now});
            acted("Body Check");
            shake(dx / d, dy / d, 0.1f, 1.3f);
            if (on(STAMINA)) r.breath = std::min(100.f, r.breath + 4.f * deb);
            if (on(CAMERA)) CAM::SHAKE_GAMEPLAY_CAM(shakeId(), 0.05f);
            static int told = 0;
            if (told++ < 8) logf("effects: body check at %.1f m/s: a shove of %.1f m/s", speed, f);
            return false;
        });
    }

    // pace. Animations slow down progressively, down to a crawl at Max: jumping, climbing, vaulting, ladders and getting
    // into vehicles (each its own anim.* row), walking and running (move.*). A jump, climb or vault that gains no height for
    // 1.5 s is let go at full speed until it ends: in 0.28.0 a slowed climb at Max could fail outright and leave the
    // character stuck. Falls, ragdolls and getting up keep the game's speed.
    sect("actions and pace");  // (0.73.79) the slow parts, for the log
    const bool entering = PED::IS_PED_GETTING_INTO_A_VEHICLE(me) != FALSE;
    const float zNow = here.z;
    int act = 0;  // 1 jump, 2 climb, 3 vault, 4 ladder, 5 getting into a vehicle
    float actSlow = 0;
    if (ladder) act = 4, actSlow = g_cfg.ladderAnim;
    else if (vault) act = 3, actSlow = g_cfg.vaultAnim;
    else if (climb) act = 2, actSlow = g_cfg.climbAnim;
    else if (jump) act = 1, actSlow = g_cfg.jumpAnim;
    else if (entering) act = 5, actSlow = g_cfg.enterAnim;
    if (act == 5 ? !on(MOVE) : !on(CLIMB)) actSlow = 0;
    static const char* const kAct[] = {"", "jump", "climb", "vault", "ladder", "vehicle entry"};
    if (act != r.act) {
        r.act = act, r.actSince = g_now, r.actZ = zNow, r.actFree = false, r.actCheckAt = g_now + 1.5;
    }
    if (act >= 1 && act <= 3 && !r.actFree) {
        r.actZ = std::min(r.actZ, zNow);  // the lowest point of the window: headway is the rise above it
        if (g_now >= r.actCheckAt) {
            if (zNow - r.actZ < 0.15f) {
                r.actFree = true;
                logf("effects: slowed %s made no headway in 1.5 s: full speed until it ends", kAct[act]);
            } else r.actZ = zNow, r.actCheckAt = g_now + 1.5;
        }
    }
    // A hard landing's limp waits until the character is up and walks (0.30.1 spent it on the knees).
    if (r.limpHold >= 0) {
        const double t = g_now - r.limpHold;
        // up and walking is when the feet pass each other; sliding or getting up from the knees isn't (0.30.2 took it for walking)
        const bool read = cfit::clockNow() - double(cfit::g_footAt.load(std::memory_order_relaxed)) * 1e-6 < 0.3;
        const float gap = cfit::g_footGap.load(std::memory_order_relaxed);
        const int ahead = gap > 0.12f ? 1 : gap < -0.12f ? -1 : 0;
        if (special || speed < 0.5f || t < 0.8) r.strides = 0, r.strideSide = 0;
        else if (ahead && ahead != r.strideSide) r.strideSide = ahead, ++r.strides;
        if (t > 20.0 || (foot && !special && speed > 0.5f && (read ? r.strides >= 2 : t > 3.0))) {
            r.limpHold = -1;
            logf("effects: up after %.1f s (%.1f m/s): limping from here for %.1f s", t, speed, r.limpShow - g_now);
        }
        else r.limpUntil += dt, r.limpShow += dt;
    }
    float rate = 1.f;
    if (act && actSlow > 0 && !r.actFree) rate = 1.f - actSlow * deb;
    else if (on(MOVE) && foot && !special) rate = 1.f - (sprint || run ? g_cfg.sprintSlow : g_cfg.walkSlow) * deb;
    if (on(SWIM) && swim) rate = 1.f - g_cfg.swimSlow * deb;
    if (g_now < r.comaUntil && foot && !special) rate -= g_cfg.comaSlow;
    if (foot && !special && !swim) rate *= std::max(0.42f, mv.rate * g_mood.rate * perk::rateBy() * g_squeeze.rate * g_crowdRate);
    {   // (0.72.0) Tight Fit Holds Back: climbing, vaulting, jumping, a ladder, crouching and the first 1.5 s of a sprint, 12 % at most
        static bool sprintWas = false;
        static double sprintFrom = -1e9;
        if (sprint && !sprintWas) sprintFrom = g_now;
        sprintWas = sprint;
        if (foot && !special && !swim && g_fitHoldNow > 0.01f && ((act >= 1 && act <= 4) || g_crouched || (sprint && g_now - sprintFrom < 1.5))) rate *= 1.f - 0.12f * std::min(1.f, g_fitHoldNow), actedFor("Tight Fit Holds Back", dt);
    }
    if ((entering || r.seated == 1) && g_seatTightNow > 0.01f) actedFor("Tight Clothes on Seats", dt);
    if (r.hot && g_heatTightNow > 0.01f && (sprint || run)) actedFor("Tight Clothes in the Heat", dt);
    if (entering || r.seated == 1) rate *= g_squeeze.rate * (1.f - 0.15f * std::min(1.f, g_seatTightNow));  // (a tight seat: in and out; 0.72.0: and tight clothes)
    if (foot && !special && !swim && g_now - g_sticky.peelAt < 1.5) rate *= 1.f - 0.25f * float(1.0 - (g_now - g_sticky.peelAt) / 1.5);  // (0.73.1) peeled off a sticky seat: the first steps slower, easing back in 1.5 s
    rate = std::max(0.25f, std::min(1.f, rate));
    rate = 1.f - (1.f - rate) * float(std::min(1.0, std::max(0.0, (g_now - g_sceneOver) / 1.5)));  // after a scene: back in over a moment
    r.rate = rate;
    if (on(MOVE) && foot && !special && rate < 0.995f) actedFor("Movement", dt);  // (0.73.0: slower than the game's own pace)
    if (r.hot && on(HEAT) && deb > 0) actedFor("Midday Heat", dt);
    // The limp itself (0.30.2): the game's hurt walk doesn't show on the played character, so the steps are made uneven: off the
    // hurt right leg quickly, slowly while the good one carries. Which leg is down comes from the feet in the pose: the one going
    // back under the body. Without them, by the clock.
    const bool limping = on(GAIT) && g_now < r.limpShow && r.limpHold < 0 && foot && !swim && !special && !act && speed > 0.3f;
    if (limping) {
        const double nowS = cfit::clockNow(), at = double(cfit::g_footAt.load(std::memory_order_relaxed)) * 1e-6;
        bool down = r.hurtDown;
        if (at > 0 && nowS - at < 0.3) {
            const float gap = cfit::g_footGap.load(std::memory_order_relaxed), d = gap - r.footWas;  // (ahead is +y)
            if (std::fabs(d) > 0.012f) down = d < 0, r.footWas = gap;
        } else down = std::fmod(g_now, 1.1) < 0.4;
        if (down != r.hurtDown && down && ++r.limpSteps == 3) logf("effects: limping: right foot down for the 3rd time (feet %s)", at > 0 && nowS - at < 0.3 ? "read" : "not read");
        r.hurtDown = down;
        const float left = float(std::min(1.0, (r.limpShow - g_now) / 2.0));  // evens out over the last two seconds
        const float to = 1.f + ((down ? 1.20f : 0.70f) - 1.f) * left * g_limp / 100.f;
        r.hitch += (to - r.hitch) * (1.f - std::exp(-float(dt) / 0.10f));
        rate = std::max(0.25f, std::min(1.15f, rate * r.hitch));
    } else r.hitch = 1.f;
    {   // and the body leans a little over the hurt leg, steadily, in and out over about a second (0.30.5 dropped at each step: too snappy)
        const bool hurt = on(GAIT) && g_now < r.limpShow && r.limpHold < 0 && foot && !swim && !special && !act;
        const float left = hurt ? float(std::min(1.0, (r.limpShow - g_now) / 2.0)) * g_limp / 100.f : 0.f, g = 1.f - std::exp(-float(dt) / 0.35f);
        r.leanTo += (left - r.leanTo) * g;                                          // twice: no jerk at either end
        r.leanSide += (0.070f * r.leanTo - r.leanSide) * g, r.leanFwd += (0.060f * r.leanTo - r.leanFwd) * g;  // 4 and 3.5 degrees
        cfit::g_leanSide.store(r.leanSide + mv.side + g_hands.tilt, std::memory_order_relaxed), cfit::g_leanFwd.store(r.leanFwd + mv.ahead + g_mood.ahead + g_squeeze.lean + g_hands.ahead, std::memory_order_relaxed);
    }
    // (0.71.5-0.73.56 lifted the pace to the game's own for 1.5 s at each press of the run key, from before the real cause of not running
    // was found, 0.71.11. It didn't decide a run either: of 40 lifts in 0.73.55's log, 20 still walked. Gone in 0.73.57.)
    if (std::fabs(rate - 1.f) > 0.001f) ourPace(me, rate), r.rateSet = true;
    else if (r.rateSet) ourPace(me, 1.0f), r.rateSet = false;
    // how fast they may go: a walk while winded or limping, no sprint while getting breath back. Held every frame, the same
    // way through the whole spell (0.28.0 let breath fall back to 75 % and sprinting came straight back: walk and sprint
    // took turns). Never in a jump, climb or fall.
    float cap = 3.f;
    if (foot && !special) {
        if (winded()) cap = 1.f;
        // (0.73.63) Getting breath back means no sprint, but not in a fight or while wanted: there the game's own stamina is the only limit
        // (the user: never a task that can't be done without turning the mod off)
        else if (r.recovering && on(STAMINA) && !(g_now < r.fightUntil || wantedNow(me) > 0)) cap = 2.f;
        else if (g_now < r.comaUntil || (on(GAIT) && g_now < r.limpShow)) cap = 2.f;
    }
    {   // (0.73.59) Never stuck. Out of breath, the limp after a hard landing and heat strain hold them to a walk: in a fight or while wanted
        // that is a run instead (still no sprint), and no hold to a walk lasts more than 6 s in one go at all. A mission can't be told
        // (this build of the game has no GET_MISSION_FLAG); the 6 s is what covers one.
        static double walkFrom = -1;
        static int told = 0;
        const bool pressed = g_now < r.fightUntil || wantedNow(me) > 0;
        if (cap <= 1.f) { if (walkFrom < 0) walkFrom = g_now; }
        else walkFrom = -1;
        if (cap <= 1.f && (pressed || g_now - walkFrom > kWalkMost)) {
            cap = 2.f;
            if (!r.walkLifted && told < 40) ++told, logf("never stuck: a run, not a walk (%s)", pressed ? (g_now < r.fightUntil ? "in a fight" : "wanted") : "held to a walk for 6 s");
            r.walkLifted = true;
        } else if (cap > 1.f || walkFrom < 0) r.walkLifted = false;
    }
    if (cap < 3.f) holdTop(r, me, cap);  // (0.71.11) once as it starts or changes, not every frame
    else if (r.blendSet) letGoTop(r, me, "the spell is over");

    // the slower ones, twice a second
    sect("slow spells and feet");  // (0.73.79) the slow parts, for the log
    if (g_now >= r.nextSlow) {
        r.nextSlow = g_now + 0.5;
        if (on(STAMINA) && deb > 0) {
            PED::_SET_STAMINA_DEPLETION_MULTIPLIER(me, (1.f + g_cfg.drain * deb) * heatMul);
            PED::_SET_STAMINA_RECHARGE_MULTIPLIER(me, std::max(0.1f, 1.f - g_cfg.recharge * deb));
            r.staminaSet = true;
        } else if (r.staminaSet) {
            PED::_SET_STAMINA_DEPLETION_MULTIPLIER(me, 1.0f), PED::_SET_STAMINA_RECHARGE_MULTIPLIER(me, 1.0f);
            r.staminaSet = false;
        }
        if (on(HEALTH) && deb > 0) PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(player, std::max(0.1f, 1.f - g_cfg.regenLoss * deb)  /* (0.71.13) a floor: at 0 health never came back */), r.regenSet = true;
        else if (r.regenSet) PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(player, 1.0f), r.regenSet = false;
        if (on(SWIM) && deb > 0) PED::SET_PED_MAX_TIME_UNDERWATER(me, g_cfg.underBase * std::max(0.6f, 1.f - g_cfg.underLoss * deb))  /* (0.73.63) at least 60 %: a dive a mission asks for stays possible */, r.underSet = true;
        else if (r.underSet) PED::SET_PED_MAX_TIME_UNDERWATER(me, g_cfg.underBase), r.underSet = false;
        // bicycles
        Vehicle v;
        bool motor = false;
        if (on(BIKES) && deb > 0 && PED::IS_PED_ON_ANY_BIKE(me)) {
            v = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
            const uint64_t m = modelOf(v);
            if (std::find(g_bikeKeys.begin(), g_bikeKeys.end(), m) == g_bikeKeys.end()) motor = true;  // (0.37.0) motorcycles and scooters: a little
            if (motor && (g_weak <= 0 || g_bikeKeys.empty())) v = Vehicle{};
        }
        float drag = 0;
        if (!alive(v) && !foot && on(MOVE) && PED::IS_PED_SITTING_IN_ANY_VEHICLE(me)) {  // (0.38.0) small cars
            const Vehicle car = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
            drag = smallCarDrag(me, car, s);
            if (drag < 0) v = car;
        }
        if (r.bike.valid() && v != r.bike) {
            if (alive(r.bike)) VEHICLE::MODIFY_VEHICLE_TOP_SPEED(r.bike, 0.f);
            r.bike = Vehicle{}, r.bikeMod = 0;
        }
        if (alive(v)) actedFor(drag < 0 ? "Small Cars Under Weight" : motor ? "Motorcycles Under Weight" : "Bicycles", 0.5f);  // (0.73.0)
        if (on(SWIM) && swim && deb > 0) actedFor("Swimming", 0.5f);
        if (alive(v)) {
            const float want = drag < 0 ? drag : motor ? -15.f * partOf(s) * g_weak / 100.f : -100.f * std::min(0.9f, g_cfg.bikeSlow * deb);
            if (v != r.bike || std::fabs(want - r.bikeMod) > 0.5f) VEHICLE::MODIFY_VEHICLE_TOP_SPEED(v, want);
            r.bike = v, r.bikeMod = want;
        }
    }

    // footing: knockdowns blocked by cause, from each cause's stage on
    if (g_now >= r.nextFoot) {
        r.nextFoot = g_now + 0.25;
        int flags = 0;
        if (on(FOOTING) && strengthK(who) > 0) flags = (s >= g_cfg.bumpsFrom ? 16 : 0) | (s >= g_cfg.objectsFrom ? 64 : 0) | (s >= g_cfg.punchesFrom ? 128 : 0);
        if (r.ragdoll & ~flags) ourRagdollOff(me, Hash(r.ragdoll & ~flags));
        if (flags) ourRagdollOn(me, flags);
        r.ragdoll = flags;
    }

    // health: a share of each hit given back (not of our own fall damage)
    sect("health and hits");  // (0.73.79) the slow parts, for the log
    int hp = ENTITY::GET_ENTITY_HEALTH(me);
    if (const float mine = on(HEALTH) && buf > 0 ? std::min(0.75f, g_cfg.resist * std::min(1.5f, buf)) : 0.f; (mine > 0 || perk::resist() > 0) && r.lastHp > 0 && hp > 0 && hp < r.lastHp) {
        const float share = 1.f - (1.f - mine) * (1.f - perk::resist());  // (0.61.0: a hearty meal)
        const int back = int(std::lround((r.lastHp - hp) * share));
        if (back > 0) {
            acted("Health");
            hp = std::min(hp + back, PED::GET_PED_MAX_HEALTH(me));
            ENTITY::SET_ENTITY_HEALTH(me, hp, Entity{}, FALSE, FALSE);
            // (0.73.62) Felt: the padding takes the hit. The user, of Health: "make it more tactile, the player should know about this" (A felt
            // reaction to hits). The belly and chest shake with it, by how much was taken back; a grunt (Effort Sound, if one is picked) and a short
            // rumble. Gun up: the belly alone, nothing on the shoulders (aim-is-the-game's).
            static double felt = 0;
            if (g_now - felt > 1.2 && partOf(s) > 0) {
                felt = g_now;
                const float k = std::min(1.f, 0.35f + float(back) / 25.f);
                if (g_gunUp) jiggle(0, 0, -0.6f, 0.5f * k * (0.45f + 0.55f * partOf(s)));
                else g_quake.left = 0, g_quake.calm = 0, quake(Quake::FRIGHT, 0.0, "a hit the padding took");
                if (g_effortSound > 0) AUDIO::PLAY_PAIN(me, g_effortSound, 0.f, FALSE, FALSE);
                if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 120, int(90.f + 120.f * k * std::min(1.f, g_rumble / 100.f)));
                static int told = 0;
                if (told++ < 40) logf("health: the padding took %d of the hit back: felt (shake %.2f%s)", back, k, g_gunUp ? ", the belly alone: the gun is up" : "");
            }
        }
    }

    // falls: the speed at touchdown says how high it was (a parachute lands slowly); a jump of 15 m in a frame is a teleport
    {
        const Vector3 p = here;
        const bool air = foot && !swim && aloft && !ENTITY::IS_ENTITY_IN_WATER(me);
        if (r.haveZ && std::fabs(p.z - r.lastZ) > 15.f) r.inAir = false, r.fallSpeed = 0;
        else if (r.haveZ && dt > 0) {
            const float vz = (p.z - r.lastZ) / dt;
            if (air) {
                if (!r.inAir) r.fallSpeed = 0;
                r.fallSpeed = std::max(r.fallSpeed, -vz);
            } else if (r.inAir && foot && r.fallSpeed > 2.6f && !ENTITY::IS_ENTITY_IN_WATER(me)) {
                r.landedAt = g_now;
                shake(0, 0, -1.f, std::min(3.2f, 0.35f * r.fallSpeed));  // the flesh goes on down
                if (g_landing > 0 && deb > 0) {  // and is pressed down and wide (0.51.0)
                    const float hard = std::min(0.055f, 0.0075f * r.fallSpeed) * (0.35f + 0.65f * std::min(1.f, deb)) * g_landing / 100.f;
                    cfit::g_landHard.store(std::min(0.10f, hard), std::memory_order_relaxed), cfit::g_landings.fetch_add(1, std::memory_order_release);
                    static int told = 0;
                    if (told++ < 20) logf("landing: %.1f m/s, squashed by about %.0f mm", r.fallSpeed, hard * 1000.f);
                    acted("Landing Squash");
                }
            }
            if (!air && r.inAir && on(CLIMB) && deb > 0 && foot && !ENTITY::IS_ENTITY_IN_WATER(me)) {
                const float h = r.fallSpeed * r.fallSpeed / (2.f * 9.81f);
                // (0.73.63) Off the far side of a fence or a wall she climbed (within 2 s of the climb) she lowers herself: 1.5 m more is safe,
                // and below 3.5 m no limp (0.73.62: a 2 m fence held her to a walk for 2 s, then no sprint for 4 s more: "stuck walking").
                const bool offClimb = g_now - r.climbEndAt < 2.0 || r.climbing;
                const float safe = lerpf(g_cfg.fallSafeChubby, g_cfg.fallSafeMax, std::min(1.f, deb)) + (offClimb ? 1.5f : 0.f);
                if (h > safe) {
                    const int dmg = int(std::lround((h - safe) * g_cfg.fallDamage * std::min(1.5f, deb)));
                    if (dmg > 0) {
                        hp = std::max(1, hp - dmg);
                        ENTITY::SET_ENTITY_HEALTH(me, hp, Entity{}, FALSE, FALSE);
                    }
                    float limp = g_cfg.limpMax * std::min(1.f, (h - safe) / 3.f) * std::min(1.f, deb);
                    if (limp > 0.2f && !(offClimb && h < 3.5f)) {
                        limp = std::max(2.f, limp);
                        r.limpUntil = std::max(r.limpUntil, g_now + limp);
                        r.limpShow = r.limpUntil + g_cfg.limpExtra, r.limpHold = g_now, r.limpSteps = 0, r.strides = 0, r.strideSide = 0;
                    }
                    if (on(CAMERA)) CAM::SHAKE_GAMEPLAY_CAM(shakeId(), 0.12f * std::min(1.5f, deb));  // the one knock: the landing
                    logf("effects: hard landing from about %.1f m (safe %.1f m): -%d health, limping %.1f s", h, safe, dmg, limp), acted("Climbing and Falls");
                } else if (h > 1.f) logf("effects: landing from about %.1f m (safe %.1f m)", h, safe);
                r.fallSpeed = 0;
            }
        }
        r.inAir = air, r.lastZ = p.z, r.haveZ = true;
    }
    if (g_limpAsk > 0) {  // (0.73.73) Try It: Limp Now, as a hard landing gives it, without the fall or the health
        if (g_now - g_limpAsk < 2.0 && foot && deb > 0) {
            r.limpUntil = std::max(r.limpUntil, g_now + 6.0);
            r.limpShow = r.limpUntil + g_cfg.limpExtra, r.limpHold = g_now, r.limpSteps = 0, r.strides = 0, r.strideSide = 0;
            logf("effects: Try It: limping 6 s (Limp Strength %d%%, Heavy Gait %s)", g_limp, on(GAIT) ? "on" : "off");
        }
        g_limpAsk = -1;
    }
    if (r.lastHp > 0 && hp < r.lastHp && g_now >= r.limpShow && !r.inAir && g_now > r.landedAt + 0.7) {  // (not by a fall)
        Ped by;
        float best = 1e9f;
        forNearby(me, [&](const Ped& e) {  // whoever of those near has hurt them, the nearest
            if (!ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(me, e, TRUE, FALSE)) return false;
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
            const float d2 = (q.x - here.x) * (q.x - here.x) + (q.y - here.y) * (q.y - here.y);
            if (d2 < best) best = d2, by = e;
            return false;
        });
        float dx = 0, dy = 0;
        if (by.valid()) {
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(by, FALSE);
            dx = here.x - q.x, dy = here.y - q.y;
        } else {  // not known: from the front
            const Vector3 fw = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
            dx = -fw.x, dy = -fw.y;
        }
        const float l = std::sqrt(dx * dx + dy * dy), v = 1.5f + std::min(1.5f, float(r.lastHp - hp) / 25.f);
        if (l > 0.05f) shake(dx / l, dy / l, 0.15f, v);
        static int told = 0;
        if (told++ < 6) logf("effects: hit for %d, %s: the body shakes at %.1f m/s", r.lastHp - hp, by.valid() ? "from somebody seen" : "from nobody seen", v);
    }
    if (r.lastHp > 0 && hp < r.lastHp && g_now >= r.limpShow) r.fightUntil = std::max(r.fightUntil, g_now + 10.0);  // hurt, and not by a fall
    r.lastHp = hp;

    // heavy hits: the melee target's health drop, made larger
    if (on(MELEE) && buf > 0 && PED::IS_PED_IN_MELEE_COMBAT(me)) {
        const Entity t = PED::GET_MELEE_TARGET_FOR_PED(me);
        if (alive(t)) {
            int thp = ENTITY::GET_ENTITY_HEALTH(t);
            if (t == r.target && r.targetHp > 0 && thp < r.targetHp && thp > 0 && !PED::IS_PED_DEAD_OR_DYING(t, TRUE) &&
                ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(t, me, TRUE, FALSE)) {
                const int extra = int(std::lround((r.targetHp - thp) * g_cfg.melee * std::min(1.5f, buf)));
                if (extra > 0) {
                    acted("Heavy Hits");
                    thp = std::max(0, thp - extra);
                    ENTITY::SET_ENTITY_HEALTH(t, thp, me, FALSE, FALSE);
                }
                ENTITY::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(t);
            }
            r.target = t, r.targetHp = thp;
        } else r.target = Entity{}, r.targetHp = -1;
    } else r.target = Entity{}, r.targetHp = -1;

    // camera. The game moves its camera only by jolts (JOLT_SHAKE), so the sway is many small ones in a steady rhythm,
    // whose strength eases in over half a second and out over a second: a gentle wobble, not a knock with each step
    // (0.28.1's were). Running, sprinting and walking out of breath from camera.from on; aiming after running; winded.
    sect("melee and camera");  // (0.73.79) the slow parts, for the log
    if (on(CAMERA) && deb > 0) {
        const float k = std::min(1.5f, deb);
        const bool stepping = foot && !special && speed > 0.8f && (sprint || run || winded());
        const float wantRun = s >= g_cfg.camFrom && stepping ? g_cfg.camBob * (0.6f + 0.4f * k) * (1.f + 0.5f * r.breath / 100.f) * (winded() ? 1.3f : 1.f) : 0.f;
        const float wantAim = r.breath > 25.f && PLAYER::IS_PLAYER_FREE_AIMING(player) ? g_cfg.aimSway * k * r.breath / 100.f : 0.f;
        const float wantDizzy = g_now < r.strainUntil ? g_cfg.dizzy * 1.5f * std::max(0.7f, k) : winded() && deb >= 0.5f ? g_cfg.dizzy * k : 0.f;
        auto ease = [&](float& v, float want) { v += (want - v) * std::min(1.f, dt / (want > v ? 0.5f : 1.0f)); };
        ease(r.swayRun, wantRun), ease(r.swayAim, wantAim), ease(r.swayDizzy, wantDizzy);
        const float amp = r.swayRun + r.swayAim + r.swayDizzy;
        if (amp > 0.002f) actedFor("Camera Effects", dt);
        if (amp > 0.002f && g_now >= r.nextJolt) {
            r.nextJolt = g_now + g_cfg.camEvery;
            const float wobble = 0.8f + 0.2f * float(std::sin(g_now * 6.2831853 * 1.6));
            CAM::SHAKE_GAMEPLAY_CAM(shakeId(), amp * wobble);
        }
    } else r.swayRun = r.swayAim = r.swayDizzy = 0;

    // sweat: up fast with effort and heat, down slowly
    {
        float want = 0;
        if (on(SWEAT) && deb > 0) {  // effort shows at once, used breath adds to it
            const float k = 0.5f + 0.5f * std::min(1.f, deb);
            const float effort = sprint ? 45.f : run ? 30.f : (climb || ladder) ? 25.f : (swim ? 0.f : 0.f);
            want = g_cfg.sweat * std::min(100.f, (effort + r.breath * 1.2f) * k + (r.hot ? (30.f + 15.f * std::min(2.f, g_heatTightNow)) * std::min(1.f, deb) : 0.f));
        }
        r.sweat = want > r.sweat ? std::min(want, r.sweat + 35.f * (g_sweatBy / 100.f) * dt) : std::max(want, r.sweat - (r.sitting ? 6.f : 1.f) * dt);
        {   // (0.72.0) a drink cools them: the heat strain halves, and some of the sweat goes
            static double cooled = -1e9;
            if (g_drankAt > cooled) cooled = g_drankAt, r.heatLoad *= 0.5f, r.sweat *= 0.7f;
        }
        if (g_now >= r.nextSweat) {
            r.nextSweat = g_now + 0.25;
            const float wet = on(SWEAT) ? std::max(r.sweat, 0.8f * g_soakNow) : r.sweat;  // (0.72.0: soaked clothes stay wet after the effort)
            if (wet > 0.5f) PED::SET_PED_SWEAT(me, wet), r.sweatSet = true, actedFor(on(SWEAT) && r.sweat >= 0.8f * g_soakNow ? "Sweat" : "Soaked Through", 0.25f);
            else if (r.sweatSet) PED::SET_PED_SWEAT(me, 0.f), r.sweatSet = false;
        }
    }

    // catching breath: out of breath and standing still, an idle: hands on knees (the game's Exhausted scenario) until
    // breath is back. Left alone it counts as rest; the stick (or an action) ends it and the character walks off, and it comes back
    // at the next stop while still out of breath. The game doesn't say the played character is in this scenario: 0.30.1 took that
    // for its end and started it again every 1.7 s, and never stopped the last one, which then played out with the character stuck
    // in it. So it is started once a stop, and every way out stops it without asking.
    sect("catch breath and walls");  // (0.73.79) the slow parts, for the log
    {
        const bool may = on(CATCH) && on(STAMINA) && deb > 0;
        if (stickPushed()) { if (r.stickSince < 0) r.stickSince = g_now; }
        else r.stickSince = -1;
        if (may) {
            const bool input = (r.recovering || r.catchState) && moveInput();
            // (a fight: nobody sits down in it, and who sits gets up. Looked at always since 0.73.59, at the top of the tick)
            // The way out. The game has several; the immediate one (until 0.30.5) jumps upright. Now its normal one, with the getting up
            // of an idle on the ground; its quick one only for a fight. First only the kind of ending is set; the tasks are cleared
            // a moment later if that alone didn't start it.
            const auto leave = [&](bool fast) {
                if (fast) ourQuickExit(me, here, 0);
                else ourNormalExit(me);
                r.catchState = 3, r.catchLeft = g_now, r.catchFast = fast, r.catchAsked = r.catchOut = false;
            };
            if (r.recovering && r.catchState == 0 && s >= g_cfg.catchFrom && r.breath > g_cfg.recoverTo + 5.f) r.catchState = 1;
            if (r.catchState == 0) r.leisure = r.atWall = r.wallTired = false;
            // (0.69.4) a weapon in the hands: never a rest (the game put the gun away for it, and they stood up), and a rest under way ends
            const bool gunOut = WEAPON::IS_PED_ARMED(me, 7) != FALSE;
            // (0.73.57) and standing: a rest started from a crouch stood her up (its scenario asks for the standing stance)
            const bool still = foot && !swim && !special && !input && !gunOut && !g_crouched && speed < 1.f && !PED::IS_PED_IN_MELEE_COMBAT(me) && !PLAYER::IS_PLAYER_FREE_AIMING(player);
            if (still) { if (r.stillSince < 0) r.stillSince = g_now; }
            else r.stillSince = -1;
            // by choice, out of breath or not: asked for (Tools), or standing beside a wall long enough
            // (0.73.79) the wall looked for ahead of time, two rays a frame, in the second and a half before Lean When Idle asks
            if (r.catchState == 0 && g_wall && g_wallIdle > 0 && s >= g_cfg.catchFrom && g_now >= r.fightUntil && r.stillSince >= 0 &&
                g_now - r.stillSince > g_wallIdle - 1.5 && g_now >= r.wallNext - 1.5)
                fanStep(me, 2);
            if (r.catchState == 0 && g_wall && s >= g_cfg.catchFrom && g_now >= r.fightUntil && r.stillSince >= 0) {
                const bool asked = g_wallAsk > 0 && g_now - g_wallAsk < 15.0 && g_now - g_wallAsk > 0.5;
                const bool idle = g_wallIdle > 0 && g_now - r.stillSince > g_wallIdle && g_now >= r.wallNext;
                if ((asked || idle) && !inScenario(me) && !TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) && !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, TRUE)) {
                    Wall w;
                    r.wallNext = g_now + 10.0;
                    if (findWall(me, s, w, false, false)) r.catchState = 1, r.leisure = true, r.wallTired = asked;
                    else if (asked) notifyf("Living Large: no flat wall within reach"), logf("effects: wall: none found (%s)", g_wallWhy);
                    else { static int told = 0; if (told < 40 && *g_wallWhy && std::strcmp(g_wallWhy, "nothing upright within 1.8 m")) ++told, logf("effects: lean when idle: no lean (%s)", g_wallWhy); }
                    g_wallAsk = -1;
                }
            }
            const auto known = [&] { return inScenario(me) || TASK::PED_HAS_USE_SCENARIO_TASK(me) != FALSE; };
            if (r.catchState == 1) {
                static Wall turnTo_;
                const auto atTheWall = [&](const Wall& w) {  // (no jump to the place: they walk the step or two)
                    if (!ourScenarioAt(me, Hash(w.hash), w.at, w.heading / kRad, -1, FALSE, FALSE, 0, -1.0f, FALSE)) { r.turnAt = -1, r.catchState = r.leisure ? 0 : 1; return; }  // (crouched)
                    r.atWall = true, r.turnAt = -1, r.wayTold = false, cfit::g_popMost.store(0.f);
                    r.catchHash = w.hash, r.catchLow = w.low, r.wallFaces = w.faces, r.wallStands = w.stands, r.wallGround = w.at.z - g_wallLift[w.hash];
                    r.catchState = 2, r.catchSince = g_now, r.catchKnown = false, r.catchGone = -1, r.catchDone = -1;
                    logf("effects: wall %.2f m away: leaning with %s (scenario %08X, heading %.0f, now %.0f, %.2f m to go)", w.far1, w.side, w.hash, w.heading,
                         ENTITY::GET_ENTITY_HEADING(me) * kRad, std::sqrt((w.at.x - here.x) * (w.at.x - here.x) + (w.at.y - here.y) * (w.at.y - here.y)));
                };
                if (r.turnAt >= 0) {  // turning first: from the right side the game plays its way in
                    const float left = std::fabs(turnTo(ENTITY::GET_ENTITY_HEADING(me) * kRad, turnTo_.heading));
                    if (input || gunOut || !foot || limpBody || g_crouched || g_now < r.fightUntil) ourClearTasks(me, FALSE, FALSE), r.turnAt = -1, r.catchState = r.leisure ? 0 : 1;
                    else if (left < 12.f || g_now - r.turnAt > 2.2) atTheWall(turnTo_);
                } else if (!r.recovering && !r.leisure) r.catchState = 0;
                else if (r.leisure && (input || r.stillSince < 0)) r.catchState = 0;
                else if (r.stillSince >= 0 && g_now - r.stillSince > 0.6 && !inScenario(me)) {
                    Wall w;
                    const bool tired = r.recovering || r.wallTired || r.breath > 35.f;
                    static bool sat = true;  // (Tools: one after the other)
                    // One of three by chance (0.33.3): standing at the wall, sitting at it (very tired only), or a rest without the
                    // wall; the kind they had last is a good deal less likely.
                    static int lastKind = -1;
                    int kind = r.wallTired ? ((sat = !sat) ? 1 : 0) : 0;
                    if (!r.leisure) {
                        float part[3] = {0.40f, on(GROUND) && r.breath > 70.f ? 0.25f : 0.f, 0.35f}, all = 0;
                        if (lastKind >= 0) part[lastKind] *= 0.3f;
                        for (float p : part) all += p;
                        float at = rnd01() * all;
                        kind = at < part[0] ? 0 : at < part[0] + part[1] ? 1 : 2;
                    }
                    r.atWall = kind != 2 && g_wall && g_now >= r.fightUntil && findWall(me, s, w, tired, kind == 1);
                    if (!r.leisure) lastKind = r.atWall ? kind : 2;
                    if (r.atWall) {
                        const float far2 = std::sqrt((w.at.x - here.x) * (w.at.x - here.x) + (w.at.y - here.y) * (w.at.y - here.y));
                        if (far2 < 0.6f && std::fabs(turnTo(ENTITY::GET_ENTITY_HEADING(me) * kRad, w.heading)) > 25.f) {
                            if (ourHeading(me, w.heading / kRad, 2200)) turnTo_ = w, r.turnAt = g_now;
                            r.atWall = false;
                        } else atTheWall(w);
                    } else if (r.leisure) r.catchState = 0;
                    else r.catchHash = pickCatch(s, r.breath, r.catchLast, g_now < r.fightUntil, r.catchLow);
                    if (!r.atWall && r.turnAt < 0 && r.catchState == 1 && r.catchHash && ourScenario(me, Hash(r.catchHash), -1, TRUE, 0, -1.0f, FALSE)) {
                        r.wayTold = false, cfit::g_popMost.store(0.f);
                        r.catchState = 2, r.catchSince = g_now, r.catchKnown = false, r.catchLast = r.catchHash, r.catchGone = -1, r.catchDone = -1;
                        logf("effects: catching breath (scenario %08X%s, breath %.0f%% used)", r.catchHash, r.catchLow ? ", on the ground" : "", r.breath);
                    }
                }
            } else if (r.catchState == 2) {
                const double t = g_now - r.catchSince;
                if (!r.catchKnown && t > 0.3 && known()) r.catchKnown = true, logf("effects: catching breath: the game reports it after %.1f s", t);
                if (!r.wayTold && t > 3.5) {
                    const float pop = cfit::g_popMost.load();
                    r.wayTold = true, logf("effects: the way into scenario %08X: the pose's largest change in a frame %.0f deg%s", r.catchHash, pop, pop > cfit::kPop ? " (a jump, eased)" : "");
                }
                if (r.atWall) {  // for the log: where they stand at it
                    static double toldFor = -1;
                    if (t > 4.0 && toldFor != r.catchSince && known()) {
                        toldFor = r.catchSince;
                        const float body = cfit::g_bodyTurn.load(), faces = ENTITY::GET_ENTITY_HEADING(me) * kRad, off = turnTo(faces + (body < 999.f ? body : 0.f), r.wallFaces), high = here.z - r.wallGround - r.wallStands;
                        logf("effects: wall: scenario %08X after %.0f s: %.0f deg off (faces %.0f, the chest %.0f from there, wanted %.0f), %.2f m too high", r.catchHash, t, off, faces, body, r.wallFaces, high);
                        if (std::fabs(off) > 60.f) g_wallTurn[r.catchHash] += off;
                        if (!r.catchLow && std::fabs(high) > 0.12f && std::fabs(high) < 1.5f) g_wallLift[r.catchHash] -= high;
                    }
                }
                if (known()) r.catchGone = -1;
                else if (r.catchGone < 0) r.catchGone = g_now;
                if (input || gunOut) {
                    leave(true);  // (0.71.4) the stick pushed, a weapon or a fight: the game's quick way out (the normal one took about 2 s)
                    logf("effects: catching breath left %s after %.1f s (breath %.0f%% used)", gunOut ? "for the weapon in the hands" : "by the player", t, r.breath);
                } else if (r.catchLow && g_now < r.fightUntil) {
                    leave(true);
                    logf("effects: catching breath: up from the ground after %.1f s: a fight", t);
                } else if (!foot || swim || limpBody || (t > 1.0 && speed > 2.f)) {  // knocked over, carried off
                    r.catchState = 0;
                    logf("effects: catching breath ended by something else after %.1f s", t);
                } else if (!r.recovering && !r.leisure) {
                    // Breath is back: the idle plays on to its own end (0.30.3 stopped it here, and the character jumped upright).
                    // Only one that doesn't end in catch.finish_seconds is asked to leave, by its own way out.
                    if (r.catchDone < 0) r.catchDone = g_now, logf("effects: breath is back after %.1f s (%.0f%% used): the idle plays to its end", t, r.breath);
                    const double more = g_now - r.catchDone;
                    if (t > 2.5 && (!r.catchKnown || (r.catchGone >= 0 && g_now - r.catchGone > 0.3))) {
                        r.catchState = 0;
                        logf("effects: catching breath: scenario %08X ended %s, %.1f s after breath was back", r.catchHash, r.catchKnown ? "by itself" : "unseen", more);
                    } else if (more > g_cfg.catchFinish) {
                        leave(false);
                        logf("effects: catching breath: scenario %08X still playing %.0f s after breath was back: asked to end", r.catchHash, more);
                    }
                } else if (!r.catchKnown && t > (r.atWall ? 7.0 : 2.5)) {  // it never started: not that one again
                    g_catchBad.push_back(r.catchHash);
                    logf("effects: catching breath: scenario %08X didn't start: left out from now on", r.catchHash);
                    r.catchState = 1;
                } else if (r.catchKnown && t > 3.0 && r.catchGone >= 0 && g_now - r.catchGone > 0.7) {  // played to its end: another
                    logf("effects: catching breath: scenario %08X ended by itself after %.1f s", r.catchHash, t);
                    r.catchState = 1;
                }
            } else if (r.catchState == 3) {
                const double t = g_now - r.catchLeft;
                const bool out = TASK::IS_PED_EXITING_SCENARIO(me, FALSE) != FALSE;
                if (out && !r.catchOut) r.catchOut = true, logf("effects: catching breath: the game plays the way out from %.2f s on%s", t, r.catchAsked ? " (tasks cleared)" : "");
                // held by the ending though the player pushes to go: cut, but only after the time a getting up takes
                const double most = r.catchFast ? 1.0 : r.catchLow ? 5.0 : 2.5;
                if (t > 0.3 && !known() && !out) {
                    logf("effects: catching breath: out of it after %.2f s%s", t, r.catchOut ? "" : " (no way out seen)");
                    r.catchState = 0;
                } else if (t > 8.0 || (t > most && (r.catchFast || (r.stickSince >= 0 && g_now - r.stickSince > 0.4)))) {
                    ourClearTasksNow(me, FALSE, FALSE);
                    logf("effects: catching breath cut off %.2f s after it was left", t);
                    r.catchState = 0;
                } else if (!r.catchAsked && !out && t > 0.2) ourClearTasks(me, FALSE, FALSE), r.catchAsked = true;
            }
        } else {
            if (r.catchState == 2) ourClearTasks(me, FALSE, FALSE);
            r.catchState = 0, r.turnAt = -1;
        }
        cfit::g_wayIn.store(r.catchState == 2 && g_now - r.catchSince < 6.0 && g_now >= r.fightUntil);
        if (r.catchState == 2) actedFor(r.atWall ? (r.leisure && !r.wallTired ? "Lean When Idle" : "Wall Leaning") : r.catchLow ? "Ground Rests" : "Catch Breath", dt);  // (0.73.0)
        // The pose lags a little in the idle and on the way out, and more for a second once the game has let go: whatever it
        // cuts short goes over softly. None in a fight, in the air or knocked over.
        const float most = r.catchLow ? 0.26f : 0.17f;
        float lag = 0;
        if (limpBody || aloft || !foot || swim) r.easeFrom = -1;
        else if (r.turnAt >= 0) lag = 0.06f;
        else if (r.catchState >= 2) lag = r.catchState == 2 ? 0.06f : 0.5f * most, r.easeFrom = g_now;
        else if (r.easeFrom >= 0) {
            const float left = 1.f - float(g_now - r.easeFrom) / 1.1f;
            if (left > 0) lag = most * left;
            else r.easeFrom = -1;
        }
        if (g_now < r.fightUntil) lag = std::min(lag, 0.06f);
        cfit::g_easeLag.store(lag, std::memory_order_relaxed);
    }

    // panting: a breath sound now and then while out of breath or catching it (the sound is picked on the page)
    sect("pant");  // (0.73.79) the slow parts, for the log
    if (g_pant > 0 && deb > 0 && (winded() || (r.catchState == 2 && r.recovering) || (r.recovering && r.breath > 60.f)) && g_now >= r.nextPant && !swim) {
        AUDIO::PLAY_PAIN(me, g_pant, 0.f, FALSE, FALSE);
        acted("Panting Sound");
        r.nextPant = g_now + g_cfg.pantEvery * (0.8f + 0.4f * rnd01());
    }

    // Running must never be lost. L3 or the sprint button while walking: the heavy gait gives way for a while (it is the game's hurt walk,
    // which doesn't run). Nothing else of ours answers the run key (0.73.57): the helpers 0.69.1-0.73.53 added are gone (crouch.inc says why).
    sect("blocks 2282-2565");  // (0.73.79) the slow parts, for the log
    {
        const bool down = runPressed(), can = foot && !swim && !special && !inScenario(me) && r.catchState < 2;
        if (down && !r.runWas && !run && !sprint && can) r.gaitOff = g_now + 20.0;
        {   // (0.50.7, 0.54.3) for the log only: what came of each press, every one by itself. Nothing here changes how they move
            struct Press { double at = -1; float wants, top, fast, cap, rate; int no, inside, seen, foes, aim, armed, melee, action; bool stick, enters; double scene; };
            static Press P[4];
            static int lines = 0, no = 0;
            const float wants = TASK::GET_PED_DESIRED_MOVE_BLEND_RATIO(me);
            const bool enters = PED::IS_PED_GETTING_INTO_A_VEHICLE(me) != FALSE || !foot;
            if (down && !r.runWas && foot && !swim && lines < 60) {
                for (Press& p : P) if (p.at < 0) {
                    VhPad pad;
                    p = Press{};
                    p.at = g_now, p.no = ++no, p.wants = p.top = wants, p.fast = speed, p.cap = cap, p.rate = r.rate, p.stick = stickPushed(), p.enters = enters, p.scene = g_now - g_sceneOver;
                    p.inside = INTERIOR::GET_INTERIOR_FROM_ENTITY(me);
                    // who saw it: 1 the game's sprint control, 2 and 4 its two for L3, 8 the pad itself
                    p.seen = (pressed("INPUT_SPRINT") ? 1 : 0) | (pressed("INPUT_FRONTEND_LS") ? 2 : 0) | (pressed("INPUT_SCRIPT_LS") ? 4 : 0) | (getPadState(&pad) && (pad.buttons & 0x0040) ? 8 : 0);
                    p.foes = 0;
                    forNearby(me, [&](const Ped& e) { p.foes += !PED::IS_PED_DEAD_OR_DYING(e, TRUE) && PED::IS_PED_IN_COMBAT(e, me); return false; });
                    p.aim = PLAYER::IS_PLAYER_FREE_AIMING(player) != FALSE, p.armed = WEAPON::IS_PED_ARMED(me, 7) != FALSE;
                    p.melee = PED::IS_PED_IN_MELEE_COMBAT(me) != FALSE, p.action = PED::IS_PED_USING_ACTION_MODE(me) != FALSE;
                    if (run || sprint) p.no = -p.no;  // already running: the press asked for something else
                    break;
                }
            }
            for (Press& p : P) {
                if (p.at < 0) continue;
                const double t = g_now - p.at;
                p.top = std::max(p.top, wants), p.fast = std::max(p.fast, speed), p.cap = std::min(p.cap, cap), p.enters = p.enters || enters;
                const bool runs = run || sprint;
                if (p.no > 0 ? !(runs || enters || t > 1.5) : t < 0.5) continue;
                char top[40];  // (0.71.11)
                topSpeedText(me, top, sizeof top);
                ++lines, logf("run key: press %d%s: %s after %.1f s (the game wanted %.1f, %.1f at most; %.1f m/s at most; our limit %.0f, the game's %s, pace %.2f; stick %s; seen by %d; interior %d; last scene %.0f s ago; "
                              "%d after them, armed %d, aiming %d, melee %d, action mode %d, special %d, idle %d, crouched %d)", std::abs(p.no), p.no < 0 ? " while running" : "",
                              runs ? "runs" : p.enters ? "getting into a vehicle" : "STILL WALKS", t, p.wants, p.top, p.fast, p.cap, top, p.rate, p.stick ? "pushed" : "not pushed", p.seen, p.inside,
                              std::min(p.scene, 9999.0), p.foes, p.armed, p.aim, p.melee, p.action, int(special), r.catchState, int(g_crouched));
                p.at = -1;
            }
        }
        r.runWas = down;
    }

    // heavy gait: the game's hurt walk from gait.from on, and while limping after a hard landing. The flag holds for a frame
    // (0.30.0 set it twice a second and nothing showed). The gait gives way when the player wants to run: the hurt walk must
    // not take running away. The limp doesn't. (The hurt walk doesn't touch the stance: _FAKE_SET_PED_LOCO_INJURED never reaches the
    // stance request in the executable.)
    {
        float g = 0;
        if (on(GAIT) && foot && !swim && !special && deb > 0 && !inScenario(me) && r.catchState != 2) {
            if (g_now < r.limpShow) g = std::min(1.f, g_limp / 100.f);
            else if (g_now < g_hurtLookUntil) g = std::max(0.5f, std::min(1.f, g_gait / 100.f));  // (0.73.73) Try It: Hurt Look Now
            else if (on(COMA) && g_now < r.comaUntil) g = 0.2f;  // the hurt look on the face: it was there in 0.30.0, which had this on
            else if (s >= g_cfg.gaitFrom && g_gait > 0 && g_now >= r.gaitOff && !sprint && !run && !(TASK::GET_PED_DESIRED_MOVE_BLEND_RATIO(me) > 1.5f) &&
                     g_now >= r.fightUntil && wantedNow(me) == 0) {
                // (0.73.59) Constant Hurt Look follows how she is: sore feet and back (from where they show in the walk), out of breath (all of
                // it while winded, less as the breath comes back), the midday heat building up (all of it in a heat strain). Fine again: gone.
                // Never in a fight or while wanted. Until now it was on all the time from High 1, tied to nothing.
                const float span = float(kStages - 1 - g_cfg.gaitFrom);
                const float sore = std::min(1.f, std::max(0.f, g_move.hurts));
                const float breath = winded() ? 1.f : r.recovering ? std::min(1.f, std::max(0.f, (r.breath - g_cfg.recoverTo) / std::max(1.f, 100.f - g_cfg.recoverTo))) : 0.f;
                const float hot = g_now < r.strainUntil ? 1.f : r.hot && g_cfg.strainAfter > 0 ? 0.6f * std::min(1.f, r.heatLoad / g_cfg.strainAfter) : 0.f;
                const float feels = std::max(sore, std::max(breath, hot));
                g = g_gait / 100.f * feels * (span > 0 ? 0.4f + 0.6f * float(s - g_cfg.gaitFrom) / span : 1.f) * std::min(1.f, deb / std::max(0.01f, partOfMax(s)));
            }
        }
        if (g > 0.01f) {
            ourHurtWalk(me, TRUE, std::min(1.f, g));
            actedFor(g_now < r.limpShow ? "Limp Strength" : s >= g_cfg.gaitFrom && g_gait > 0 && !(on(COMA) && g_now < r.comaUntil) ? "Constant Hurt Look" : "Heavy Gait", dt);
            if (!r.gaitSet && g_now >= r.nextGait) r.nextGait = g_now + 10.0, logf("effects: heavy gait %.2f%s", g, g_now < r.limpShow ? " (limping)" : "");
            r.gaitSet = true;
        } else if (r.gaitSet) ourHurtWalk(me, FALSE, 0.f), r.gaitSet = false;
    }

    // food coma: a meal seen (eat scenarios, coma.eat_seconds of it) or Tools > Big Meal: sway, slower, no sprint for a while
    if (on(COMA) && foot && !life::weighs()) {  // (with the scale on: a full stomach, weight.inc)
        if (eating(me)) r.eaten += dt;
        else {
            if (r.eaten >= g_cfg.comaEat && g_now >= r.comaUntil) startComa(s, "a meal seen");
            r.eaten = 0;
        }
    }
    {
        const bool coma = on(COMA) && g_now < r.comaUntil;
        if (coma) {
            const float left = float((r.comaUntil - g_now) / std::max(1.0, r.comaTotal));
            const float wob = g_stagger / 100.f * std::min(1.f, 0.2f + left * 4.f);  // whole until the last fifth, then fades out
            ourSway(me, TRUE, wob), r.drunkSet = true, leftOnSway(true);
            actedFor("Food Coma", dt);
            if (wob > 0.01f) actedFor("Food Coma Stagger", dt);
            if (g_now >= r.nextComaLog) {
                r.nextComaLog = g_now + 10.0;
                logf("effects: food coma: drunkness set %.2f, the game has %.2f", wob, PED::_GET_PED_DRUNKNESS(me));
            }
        } else if (r.drunkSet) swayOff(me), r.drunkSet = false;
    }

    // effort and burn for Lifestyle (conditioning, metabolism, the journal); heavier stages burn more
    {
        float e = 0, b = 0;
        const bool bike = PED::IS_PED_ON_ANY_BIKE(me) && speed > 2.f;
        if (sprint) e = 1.f, b = 0.4f;
        else if (run) e = 0.5f, b = 0.15f;
        else if (swim) e = 0.8f, b = 0.3f;
        else if (ladder || climb) e = 1.f, b = 0.3f;
        else if (bike) e = 0.4f, b = 0.2f;
        else if (foot && speed > 0.5f) b = 0.06f;
        if (jump && !r.wasJumpLife) b += 0.5f / std::max(0.001f, dt);
        r.wasJumpLife = jump;
        const float metres = foot && !special && speed < 12.f ? speed * dt : 0.f;
        life::effort(who, e * dt, b * dt * (1.f + 0.5f * partOfMax(s)), metres, sprint ? dt : 0.f, swim ? dt : 0.f);
    }
    // the moving body (0.31.0): from Chubby 1 breathing and a waddle in step with the feet; from High 1 leaning back to carry
    // the belly, and everybody heavy sinks forward when out of breath. The pose does the rest, at its own pace (cfit::Alive).
    {
        const float part = partOf(s), used = on(STAMINA) && deb > 0 ? std::max(r.breath / 100.f, winded() ? 1.f : std::max(0.65f * mv.heave * std::min(1.f, g_effort / 100.f), 0.18f * std::min(1.5f, mv.carry))) : sprint ? 0.6f : run ? 0.35f : 0.f;
        const bool aims = PLAYER::IS_PLAYER_FREE_AIMING(player) != FALSE;
        const bool walks = foot && !swim && !special && !act && r.catchState == 0 && !aims;
        float post = 0;
        if (foot && !swim && !special && !act && r.catchState < 2 && !aims && !inScenario(me)) {
            const float carry = std::min(1.f, std::max(0.f, 0.4f + 0.6f * float(s - 8) / float(kStages - 9))) * (s >= 8 ? 1.f : 0.f);
            post = -0.125f * carry * (sprint || run ? 0.4f : 1.f) + 0.20f * std::max(0.f, (used - 0.5f) * 2.f) * std::min(1.f, 0.35f + part) * (part > 0 ? 1.f : 0.f);
            post += 0.130f * cfit::g_tiredStand.load(std::memory_order_relaxed) * std::min(2.f, g_standBy / 100.f);  // (0.53.0) tired of standing they sink forward (0.73.68: 0.130, was 0.075: "the animation is too subtle")
            post *= g_posture / 100.f;
        }
        g_twinWaddle = 0.160f * part * g_waddle / 100.f;
        const bool spot = foot && !swim && !special && !act && !aims && r.catchState == 0 && cfit::g_sitNow.load(std::memory_order_relaxed) < 0.2f;
        {   // (0.50.9) tired of standing: after a while on the spot (0.53.0: three quarters of a minute at Max, up to two and a half at the first stages; a minute
            // and four before) they go from one leg to the other by themselves, over the next minute and a half (three before) more and more: further over,
            // sinking forward, breathing harder, hands to the back, a sigh, sorer feet. Sitting or leaning takes it away in seconds, walking slowly. Never in a fight.
            static double stood = 0, fightAt = -100, look = 0;
            static int said = 0, shifts = 0;
            static float side = 0;
            const bool still = spot && speed < 0.4f && !g_crouched;
            if (still && g_now >= look) {  // (only looked at while they stand)
                look = g_now + 1.0;
                bool fight = g_now < r.fightUntil || PED::IS_PED_IN_MELEE_COMBAT(me) || PED::IS_PED_SHOOTING(me) || wantedNow(me) > 0;
                if (fight) fightAt = g_now;
            }
            const bool rests = r.catchState != 0 || cfit::g_sitNow.load(std::memory_order_relaxed) > 0.6f || !foot || swim;
            const float by = std::min(3.f, g_standBy / 100.f);
            const double from = (150.0 - 105.0 * part) / std::max(0.5f, std::min(2.f, by)), more = 90.0;
            const double stoodWas = stood;
            stood = still ? std::min(from + more, stood + dt) : std::max(0.0, stood - (rests ? 30.0 : 2.0) * dt);
            const float tired = still && part > 0 && deb > 0 && g_now - fightAt > 10.0 && !inScenario(me) ? float(std::min(1.0, std::max(0.0, (stood - from) / more + 0.25) * (stood >= from ? 1.0 : 0.0))) : 0.f;
            cfit::g_tiredStand.store(g_standBy > 0 ? tired : 0.f, std::memory_order_relaxed), cfit::g_onSpot.store(still && (g_dance > 0 || (g_standBy > 0 && tired > 0)) ? 1.f : 0.f, std::memory_order_relaxed);
            if (tired <= 0 && stood < from * 0.5) said = 0;
            if (tired > 0 && g_standBy > 0) actedFor("Tired of Standing", dt);
            if (tired > 0 && !said && g_standBy > 0) said = 1, logf("shifting: tired of standing after %.0f s", stood);
            static double sighAt = 0, restSaid = -1e9;
            if (g_standBy > 0 && tired > 0.55f) {
                if (said == 1) {
                    said = 2, sighAt = g_now + 3.0, tips::due(tips::STAND);
                    if (on(NOTICES)) newsf(news::TOAST, "Living Large: %s has been standing for long: a seat or a wall to lean on would help", whoName(who));
                }
                if (g_now >= sighAt) sighAt = g_now + 45.0 + 30.0 * rnd01(), g_mood.sigh = true;
                if (g_soreBy > 0) { Tired& w = g_tired[moodWho(who)]; w.sore = std::min(100.f, w.sore + kSoreBuild * float(dt) * tired * by * 100.f / 1200.f), w.deep = std::max(w.deep, w.sore); }
            }
            if (rests && foot && !swim && stoodWas > from + 0.4 * more && g_standBy > 0 && g_now - restSaid > 60.0) restSaid = g_now, g_mood.sigh = !quietSeat(), logf("shifting: off their feet at last");
            const float sh = still ? cfit::g_shiftNow.load(std::memory_order_relaxed) : 0.f;
            if (std::fabs(sh) > 0.35f && sh * side <= 0) {  // over to the other leg: the belly comes after
                const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
                const float way = sh > 0 ? 1.f : -1.f;
                if (side != 0) acted("Dancing and Shifting");
                if (side != 0) shake(f.y * way, -f.x * way, -0.25f, (0.10f + 0.16f * part) * std::max(std::min(2.f, g_dance / 100.f), std::min(2.f, by) * (tired > 0 ? 1.f + tired : 0.f)));
                side = way;
                if (++shifts <= 12) logf("shifting: over the %s leg (%.2f%s)", sh > 0 ? "right" : "left", sh, tired > 0 ? ", tired of standing" : "");
            } else if (!still) side = 0;
        }
        const float wad = walks && speed > 0.4f ? 0.160f * part * (sprint ? 0.35f : run ? 0.55f : 1.f) * g_waddle / 100.f * mv.waddle * (cfit::g_gesture[0].load(std::memory_order_relaxed) == arms::HOLD || cfit::g_gesture[1].load(std::memory_order_relaxed) == arms::HOLD ? 0.80f : 1.f) :  // (a hand on the back: it is held still)
                         
                          // on the spot: dancing by the feet (0.36.0), shifting about by where the hips are between them (0.50.9, shift.inc)
                          // (0.73.68) tired of standing: wider (0.20, was 0.14) and no longer only as far as Waddle allows (a low Waddle hid it)
                          spot ? std::max(0.140f * part * g_dance / 100.f * std::min(1.f, g_waddle / 100.f),
                                          0.200f * part * cfit::g_tiredStand.load(std::memory_order_relaxed) * (1.f + 1.6f * std::min(2.f, g_standBy / 100.f))) : 0.f;
        r.posture += (post - r.posture) * (1.f - std::exp(-dt / 0.7f)), r.waddle += (wad - r.waddle) * (1.f - std::exp(-dt / 0.4f));
        cfit::g_posture.store(r.posture, std::memory_order_relaxed), cfit::g_waddle.store(std::min(0.36f, r.waddle), std::memory_order_relaxed);
        if (g_waddle > 0 && r.waddle > 0.004f) actedFor("Waddle", dt);  // (0.73.0)
        if (g_posture > 0 && std::fabs(r.posture) > 0.004f) actedFor("Heavy Posture", dt);
        if (part > 0 && !swim && !g_scene) { if (g_breathing > 0) actedFor("Belly Breathing", dt); if (g_chestAir > 0) actedFor("Chest Breathing", dt); }
        cfit::g_breathUsed.store(std::max(used, 0.35f * cfit::g_tiredStand.load(std::memory_order_relaxed) * std::min(1.6f, g_standBy / 100.f)), std::memory_order_relaxed), cfit::g_breathAmt.store(swim ? 0.f : g_breathing / 100.f, std::memory_order_relaxed), cfit::g_chestAmt.store(swim || part <= 0 ? 0.f : g_chestAir / 100.f, std::memory_order_relaxed);
    }
    // A vehicle dips once as they sit down in it, and a little as they push themselves out (0.31.1; 0.31.0 pushed all the time, which got into
    // the driving): half a second's push on the suspension at the seat, in metres a second per second, then the springs do the rest. Only
    // on its wheels and (almost) standing.
    {
        const int timer = MISC::GET_GAME_TIMER();
        const float step = r.lastTimer ? std::min(0.1f, float(timer - r.lastTimer) / 1000.f) : 0.f;
        r.lastTimer = timer;
        const bool in = !foot && PED::IS_PED_SITTING_IN_ANY_VEHICLE(me) != FALSE;
        auto dip = [&](float part, const char* what) {
            if (!alive(r.ride) || g_dip <= 0 || partOf(s) <= 0 || ENTITY::GET_ENTITY_SPEED(r.ride) >= 2.f) return;
            r.dip = 9.81f * 1.1f * partOf(s) * part * g_dip / 100.f, r.dipAt = 0, r.dipX = 0;
            logf("effects: vehicle dips as they get %s: %.2f of gravity at most, for half a second", what, r.dip / 9.81f), acted("Vehicle Dip");
        };
        // Getting in: so long after they stand at it. The game doesn't always say so (IS_PED_GETTING_INTO_A_VEHICLE stayed false on most entries
        // from right beside it, 0.31.2), so everything that may tell is asked, the button last: with the vehicle they were in before.
        const double sinceOut = g_now - r.outAt;
        if (!in && foot && sinceOut > 1.0 && pressed("INPUT_ENTER")) r.pressAt = g_now;
        int told = 0;
        Vehicle v;
        if (!in) {
            if (PED::IS_PED_GETTING_INTO_A_VEHICLE(me)) told |= 1;
            for (int all = 0; all < 2 && !alive(v); ++all) v = PED::GET_VEHICLE_PED_IS_ENTERING(me, all);
            if (alive(v)) told |= 2;
            if (PED::IS_PED_ENTERING_ANY_TRANSPORT(me)) told |= 4;
            if (sinceOut > 2.5 || (told & 3)) {
                if (!alive(v)) v = PED::GET_VEHICLE_PED_IS_USING(me, TRUE), told |= alive(v) ? 8 : 0;
                if (PED::IS_PED_IN_ANY_VEHICLE(me, TRUE, FALSE, FALSE)) told |= 16;
            }
            if (g_now - r.pressAt < 6.0) told |= 32;
            // (8 may just be the last one used, 16 only counts once they aren't on their feet: neither says so by itself)
            if (!(told & (1 | 2 | 4 | 32)) && !((told & 16) && !foot)) told = 0;
            if (told && !alive(v) && alive(r.ride)) v = r.ride;
        }
        bool beside = false;
        if (told && alive(v)) {
            if (r.enterAt < 0) r.enterAt = g_now, r.dipped = false, r.besideAt = -1;
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(v, FALSE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
            const float x = (here.x - q.x) * f.y - (here.y - q.y) * f.x, y = (here.x - q.x) * f.x + (here.y - q.y) * f.y;
            beside = std::fabs(x) < 1.8f && std::fabs(y) < 4.f;
            // (0.73.61) The enter button also opens the trunk and the hood (the user: "make it so the car does not dip when we open the trunk or
            // the hood"). There the press was the only sign (told 32, 0.2 m to the side, 3.8 m back), and it counted as getting in. With the press
            // alone it is getting in only at a door: beside the body, not at its ends.
            if (!(told & (1 | 2 | 4 | 16)) && (std::fabs(x) < 0.6f || std::fabs(y) > 2.f) && beside) {
                static double nextEnd = 0;
                if (g_now >= nextEnd) nextEnd = g_now + 5.0, logf("effects: at the vehicle's end (%.2f to the side, %.2f along), only the button: the trunk or the hood, no dip", x, y);
                beside = false;
            }
            if (beside && r.besideAt < 0) r.besideAt = g_now;
            if (!beside) r.besideAt = -1;
            static int lines = 0;
            static double nextLine = 0;
            if (beside && g_now >= nextLine && lines < 60) ++lines, nextLine = g_now + 0.4, logf("probe: getting in: told by %d, %.1f s at it, %.2f to the side, %.2f along", told, g_now - r.besideAt, x, y);
            if (beside && !r.dipped && g_now - r.besideAt >= g_dipDelay) r.ride = v, r.dipped = true, r.dippedAt = g_now, dip(1.f, "in");
        }
        if (in) r.ride = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        if (r.seated == 0 && in) {
            logf("effects: in the seat %.1f s after the order, %.1f s after reaching it%s", r.enterAt >= 0 ? g_now - r.enterAt : -1.0, r.besideAt >= 0 ? g_now - r.besideAt : -1.0, r.dipped ? "" : " (no dip yet: now)");
            if (!r.dipped && g_now - r.dippedAt > 8.0) dip(1.f, "in");  // quicker than the delay, or nothing told
        }
        if (r.seated == 1 && !in) r.outAt = g_now, r.pressAt = -100, dip(0.6f, "out");
        if (in || !told) r.enterAt = r.besideAt = -1, r.dipped = false;
        r.seated = in;
        squeezeTick(me, who, s, dt, here, alive(v) ? v : r.ride, !in && told && beside, in, foot && !special && !swim, speed);
        constexpr float kDip = 0.5f;
        if (r.dipAt < kDip) {
            const Vehicle v = r.ride;
            if (!alive(v) || ENTITY::GET_ENTITY_SPEED(v) > 4.f || !VEHICLE::IS_VEHICLE_ON_ALL_WHEELS(v) || ENTITY::IS_ENTITY_IN_WATER(v) || ENTITY::GET_ENTITY_UPRIGHT_VALUE(v) < 0.7f) r.dipAt = 1e9f;
            else if (step > 0) {
                // the push of this step, from the curve's own sum: the same at any frame rate
                auto sum = [&](float t) { return kDip / 3.14159265f * (1.f - std::cos(3.14159265f * std::min(1.f, t / kDip))); };
                const float dv = r.dip * (sum(r.dipAt + step) - sum(r.dipAt));
                r.dipAt += step;
                const Vector3 q = ENTITY::GET_ENTITY_COORDS(v, FALSE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
                Vector3 at, down;
                at.x = (here.x - q.x) * f.y - (here.y - q.y) * f.x, at.y = (here.x - q.x) * f.x + (here.y - q.y) * f.y, at.z = 0;
                if (!std::isfinite(at.x + at.y)) at.x = at.y = 0;
                at.x = r.dipX != 0 ? r.dipX : std::max(-0.6f, std::min(0.6f, at.x)), at.y = std::max(-1.2f, std::min(1.2f, at.y));
                down.x = down.y = 0, down.z = -dv;
                ENTITY::APPLY_FORCE_TO_ENTITY(v, 1, down, at, 0, TRUE, TRUE, TRUE, FALSE, TRUE);
            }
        }
    }
    // Eating is an item in use, its states one after another (an empanada, 8 s: C6C22FAF 4B77B945 B4696083 DA904D45); which item isn't known yet: the items in use, and the body's most health and
    // stamina, for the log.
    {
        static int told = 0;
        const bool uses = TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) != FALSE;
        static bool used = false;
        static uint32_t wasItem = 0, wasState = 0;
        if (uses || used) {
            const uint32_t item = uses ? uint32_t(TASK::GET_ITEM_INTERACTION_ITEM_ID(me, TRUE)) : 0, state = uses ? uint32_t(TASK::GET_ITEM_INTERACTION_STATE(me)) : 0;
            if ((uses != used || item != wasItem || state != wasState) && told < 80) ++told, logf("probe: item in use %d: item %08X, state %08X, health %d", int(uses), item, state, hp);
            used = uses, wasItem = item, wasState = state;
        }
        if (g_now >= r.nextProbe) {
            const int top = ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE);
            const float st = PED::_GET_PED_MAX_STAMINA(me);
            if (r.maxHp && (top != r.maxHp || std::fabs(st - r.maxSt) > 0.5f) && told < 80)
                ++told, logf("probe: most health %d -> %d, most stamina %.0f -> %.0f (health %d)", r.maxHp, top, r.maxSt, st, hp);
            r.maxHp = top, r.maxSt = st;
        }
    }
    sect("task probe");  // (0.73.79) the slow parts, for the log
    if (g_now >= r.nextProbe && r.seenTasks < 40) {
        r.nextProbe = g_now + 0.25;
        uint32_t t = 0;
        if (r.catchState == 0 && TASK::PED_HAS_USE_SCENARIO_TASK(me)) t = uint32_t(TASK::_GET_SCENARIO_POINT_TYPE_PED_IS_USING(me)), t = t ? t : 1;
        if (t != r.seenTask) {
            r.seenTask = t;
            if (t) {
                uint32_t eats = 0;
                for (uint32_t h : kEat) if (PED::IS_PED_USING_SCENARIO_HASH(me, Hash(h))) eats = h;
                ++r.seenTasks, logf("probe: the game has the character in a scenario: type %08X, eating %08X, using any %d", t, eats, int(inScenario(me)));
            }
        }
    }
    {
        static double next = 0;
        static int lines = 0;
        if (g_now >= next && lines < 20) {
            if (next > 0) ++lines, logf("lean for the hair: put into %d copies, %d had it, taken out of %d; %d poses took their copies' lean", cfit::g_leanIn[0].exchange(0), cfit::g_leanIn[1].exchange(0), cfit::g_leanIn[2].exchange(0), cfit::g_leanIn[3].exchange(0));
            if (const int fades = cfit::g_leakN.exchange(0); next > 0 && fades) logf("lean: %d fades of the game's had it in them already, taken out by up to %.1f deg", fades, cfit::g_leakMost.exchange(0.f));
            if (const float far_ = cfit::g_watchOff.exchange(0.f); next > 0 && far_ > 0.f) logf("watch: on the %s wrist, taken along by up to %.0f mm", cfit::g_watchSide.load() ? "right" : "left", far_ * 1000.f);
            if (next > 0) { int a[4]; for (int i = 0; i < 4; ++i) a[i] = cfit::g_armIn[i].exchange(0); if (a[0] + a[1] + a[2] + a[3]) logf("worn on the arms: put into %d copies, %d had it, taken out of %d; %d poses took their copies' arm", a[0], a[1], a[2], a[3]); }
            if (next > 0) logf("lean: largest step in a frame %.2f deg, longest frame %.0f ms", cfit::mainLife().steady.most * 57.2958f, cfit::mainLife().steady.slow * 1000.f);
            cfit::mainLife().steady.most = cfit::mainLife().steady.slow = 0;
            next = g_now + 60.0;
        }
    }
    sect("hands and gaze");  // (0.73.79) the slow parts, for the log
    {   // hands and gaze (0.38.0)
        const bool aims = PLAYER::IS_PLAYER_FREE_AIMING(player) != FALSE, seat = g_move.seated && foot;
        const bool may = foot && !swim && !special && !aims && !g_gunUp && !act && r.catchState == 0 && g_now >= r.fightUntil && wantedNow(me) == 0;  // (g_gunUp: 0.73.59)
        // (0.71.5) a weapon in the hands, aimed or not: no pat, rub or hand on the hips (one under way ends)
        gestureTick(me, s, dt, here, g_kept[moodWho(who)], may && !sprint && !run && !g_crouched && (seat || !inScenario(me)) && !WEAPON::IS_PED_ARMED(me, 7), seat, speed);
        {   // the world around them (world.inc, 0.49.0)
            const float part = partOf(s);
            const bool calm = !special && !aims && !act && g_now >= r.fightUntil && wantedNow(me) == 0;
            waterTick(me, dt, here, foot, special, swim, part);
            quakeTick(me, who, dt, here, foot, special, swim, speed, part);
            furnitureTick(me, here, who, calm && foot && !swim, part);
            crowdTick(me, dt, here, calm && foot && !swim && !inScenario(me), speed, part);
            stickTick(dt, r.hot || std::max(r.sweat, g_soakNow) > 40.f, foot, special, part);
        }
        // (0.73.62) Belly as a Shelf removed (the user: "Remove it"); shelf.inc only clears away a thing an earlier copy left
        gazeTick(me, dt, here, g_kept[moodWho(who)], may, partOf(s));
    }
    // (0.71.0) The pause menu stops our frames, and the overlay keeps the last picture it was given: so from the moment the pause
    // button goes down nothing of ours is drawn, for a moment. If the game paused, its menu comes up over a picture without them.
    {
        static double hideUntil = -1;
        VhPad pad;
        const bool asks = pressed("INPUT_FRONTEND_PAUSE") || pressed("INPUT_FRONTEND_PAUSE_ALTERNATE") || pressed("INPUT_FRONTEND_START") ||
                          (GetAsyncKeyState(VK_ESCAPE) & 0x8000) || (getPadState(&pad) && (pad.buttons & 0x0010));
        if (asks) hideUntil = g_now + 0.6;
        if (g_now >= hideUntil) {
            life::drawMirror();
            drawStatus(who, s);
        }
    }
    mateTick(me, who);
    sect("the rest");
}

// ---- the page --------------------------------------------------------------------------------------------------------
std::string pctText(float f) {
    char b[16];
    snprintf(b, sizeof b, "%.0f%%", f * 100.f);
    return b;
}
// What the effects are at a stage, in a line (for the notice and the page).
std::string summary(int s) {
    const int who = g_run.who >= 0 ? g_run.who : (g_pedWho >= 0 ? g_pedWho : LUCIA);
    const float deb = debOf(who, s, false), buf = bufOf(who, s);
    if (deb <= 0 && buf <= 0) return "No effects at this stage.";
    std::string t;
    char b[96];
    if (on(MOVE)) snprintf(b, sizeof b, "Run -%s. ", pctText(std::min(0.75f, g_cfg.sprintSlow * deb)).c_str()), t += b;
    if (on(STAMINA)) {
        const float sprintFor = g_cfg.sprintChubby / (1.f + deb * (g_cfg.sprintChubby / g_cfg.sprintMax - 1.f));
        snprintf(b, sizeof b, "Stamina x%.1f, %.0f s of sprint. ", 1.f + g_cfg.drain * deb, sprintFor), t += b;
    }
    if (on(HEALTH)) snprintf(b, sizeof b, "Damage -%s. ", pctText(std::min(0.75f, g_cfg.resist * std::min(1.5f, buf))).c_str()), t += b;
    if (on(MELEE)) snprintf(b, sizeof b, "Hits +%s.", pctText(g_cfg.melee * std::min(1.5f, buf)).c_str()), t += b;
    return t;
}
void txtNow(void*, char* o, uint32_t n) {
    if (!g_on || !g_enabled || g_profile) return (void)snprintf(o, n, "off");
    if (g_run.stage < 0 || !g_run.ped.valid()) return (void)snprintf(o, n, "play as Jason or Lucia");
    snprintf(o, n, "%s%s: pace %.0f%%, debuffs %.0f%%, buffs %.0f%%", kStageName[g_run.stage], g_testStage >= 0 ? " (test)" : "", g_run.rate * 100.f,
             g_run.deb * 100.f, g_run.buf * 100.f);
}
void txtBreath(void*, char* o, uint32_t n) {
    if (!g_on || !g_enabled || g_profile || !g_run.ped.valid()) return (void)snprintf(o, n, "-");
    std::string extra;
    char b[48];
    if (g_now < g_run.limpUntil) snprintf(b, sizeof b, ", limping %.0f s", g_run.limpUntil - g_now), extra += b;
    else if (winded()) snprintf(b, sizeof b, ", winded %.0f s", g_run.windedUntil - g_now), extra += b;
    else if (g_run.recovering) snprintf(b, sizeof b, ", no sprint until %.0f%%", g_cfg.recoverTo), extra += b;
    if (secondWind()) snprintf(b, sizeof b, ", second wind %.0f s", g_run.windUntil - g_now), extra += b;
    if (g_run.hot) extra += ", midday heat";
    snprintf(o, n, "%.0f%% used%s", g_run.breath, extra.c_str());
}
void txtStamina(void*, char* o, uint32_t n) {
    const Run& r = g_run;
    if (!g_on || !g_enabled || g_profile || !r.ped.valid()) return (void)snprintf(o, n, "-");
    if (!(r.gameMax > 1.f && r.gameMax < 100000.f)) return (void)snprintf(o, n, "can't be read: breath alone");
    snprintf(o, n, "%.0f of %.0f%s", r.gameSt, r.gameMax, !r.staminaTrusted ? " (not seen full yet)" : r.pushing ? ", kept with breath" : ", read only");
}
void txtSummary(void*, char* o, uint32_t n) {
    const int s = g_run.stage >= 0 ? g_run.stage : stageOf(g_pedWho >= 0 ? g_pedWho : LUCIA);
    snprintf(o, n, "%s", s < 0 ? "-" : summary(s).c_str());
}
void onOn(void*, int32_t v) { g_on = v != 0; }
void onGroup(void* u, int32_t v) {
    const int g = int(reinterpret_cast<intptr_t>(u));
    if (g >= 0 && g < GROUPS) g_group[g] = v != 0;
}
void onStrength(void*, int32_t v) { g_strength = std::max(0, std::min(200, v)); }
void onCond(void*, int32_t v) { g_condOn = v != 0; }
void onGait(void*, int32_t v) { g_gait = std::max(0, std::min(100, v)); }
int pct(int32_t v) { return std::max(0, std::min(300, v)); }
void onChestAir(void*, int32_t v) { g_chestAir = pct(v); }
void onBreathing(void*, int32_t v) { g_breathing = pct(v); }
void onWaddle(void*, int32_t v) { g_waddle = pct(v); }
void onPosture(void*, int32_t v) { g_posture = pct(v); }
void onRipple(void*, int32_t v) { g_ripple = pct(v); }
void onDip(void*, int32_t v) { g_dip = pct(v); }
void onDipDelay(void*, float v) { g_dipDelay = std::max(0.f, std::min(5.f, v)); }
void onLeanCopies(void*, int32_t v) { cfit::g_leanCopies.store(v != 0); }
void onLimp(void*, int32_t v) { g_limp = std::max(0, std::min(200, v)); }
void onStagger(void*, int32_t v) { g_stagger = std::max(0, std::min(100, v)); }
void onPant(void*, int32_t v) {
    g_pant = std::max(0, std::min(8, v));
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (g_pant > 0 && alive(me)) AUDIO::PLAY_PAIN(me, g_pant, 0.f, FALSE, FALSE);  // heard at once: pick by ear
}
void onCharStrength(void* u, int32_t v) { g_charStrength[int(reinterpret_cast<intptr_t>(u)) & 1] = std::max(0, std::min(200, v)); }
void onDiff(void* u, int32_t v) { g_diff[int(reinterpret_cast<intptr_t>(u)) & 1] = std::max(0, std::min(2, v)); }
void onTest(void*, int32_t v) { g_testStage = v <= 0 ? -1 : std::min(kStages - 1, v - 1); }

void txtSore(void*, char* o, uint32_t n) {
    const Tired& w = g_tired[g_run.who == JASON ? 0 : 1];
    snprintf(o, n, "feet and back %.0f%%, thighs %.0f%%", w.sore, w.chafe);
}
void makePage(void* c, KeroMenu main) {
    const KeroMenu page = g_api->menu_create(c, "Living Large Effects");
    g_api->add_link(c, main, "Effects", "How the weight changes the way the character moves: debuffs and buffs that grow from Chubby 1 to Max.", page);
    g_api->add_info(c, page, "Now", "The stage the effects follow, how fast the legs move now, and how strong the debuffs and buffs are.", txtNow, nullptr);
    g_api->add_info(c, page, "Breath", "Sprinting, swimming, ladders, jumps and climbs use it, rest brings it back. Empty: no sprinting until it is back under 40 % "
                    "used, and from High 1 on a walk for a while first.", txtBreath, nullptr);
    g_api->add_info(c, page, "Game Stamina", "The game's own stamina, kept as one meter with Breath: whichever runs out first empties the other.", txtStamina, nullptr);
    g_api->add_info(c, page, "At This Stage", "The main numbers at the stage now.", txtSummary, nullptr);
    std::vector<KeroItem> saved;
    saved.push_back(g_api->add_toggle(c, page, "Effects", "Off: none of this page, and none of the moving body the weight brings elsewhere either: belly and chest breathing, waddle and posture, gestures and gaze, skin sounds, catching breath, mood and strangers, furniture, crowds and vehicle dips. The body's size and the clothes fit stay. Only with Mod Profile Full.", g_on ? 1 : 0, onOn, nullptr));
    saved.push_back(g_api->add_int(c, page, "Strength", "Percent, for both characters, of the slowdowns and buffs effects.ini gives. Each character's Difficulty and Strength below are multiplied with it. Not for Small Cars and Motorcycles Under Weight, which have their own.", g_strength, 0, 200, 10, "%d%%", onStrength, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Tall Walls Out of Reach", "From High 1, climbs higher than 3 m (1.8 m at Max) are given up; fences and ledges still work. "
                                      "Needs Climbing and Falls. Off: every climb the game allows.", g_tallOut ? 1 : 0, [](void*, int32_t v) { g_tallOut = v != 0; }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Conditioning Eases Debuffs", "The fitter (Goals and Journal > Conditioning, 0-100), the smaller the debuffs and the larger "
                                      "the buffs: at 100, debuffs -40 % and buffs +25 %.", g_condOn ? 1 : 0, onCond, nullptr));
    g_api->add_header(c, page, "Profiles");
    static const char* const kDiff[] = {"Casual", "Realistic", "Hardcore"};
    for (int w : {LUCIA, JASON}) {
        void* u = reinterpret_cast<void*>(intptr_t(w));
        char label[48], label2[48];
        snprintf(label, sizeof label, "%s: Difficulty", whoName(w));
        snprintf(label2, sizeof label2, "%s: Strength", whoName(w));
        saved.push_back(g_api->add_list(c, page, label, "All of this character's effects at once: Casual half, Realistic as effects.ini gives them, Hardcore 1.6 times "
                                        "(difficulty.* in effects.ini).", kDiff, 3, g_diff[w], onDiff, u));
        saved.push_back(g_api->add_int(c, page, label2, "This character's effects, percent, on top of Strength and Difficulty.", g_charStrength[w], 0, 200, 10, "%d%%",
                                       onCharStrength, u));
    }
    g_api->add_header(c, page, "Debuffs");
    struct Row { Group g; const char* label; const char* desc; };
    static const Row kRows[] = {
        {MOVE, "Movement", "Walking, running and getting into vehicles slower."},
        {STAMINA, "Stamina and Breath", "Stamina drains faster and refills slower; out of breath sooner, then no sprinting for a while (a walk first from High 1)."},
        {CLIMB, "Climbing and Falls", "Jumps, climbs, vaults and ladders slower, down to a crawl at Max, and they cost breath; tall walls out of reach from High 1 (fences and ledges still work); hard landings hurt from lower and leave you limping."},
        {SWIM, "Swimming", "Slower in the water, and a shorter breath underwater."},
        {HEALTH, "Health", "Two sides in one switch. Harder: health refills slower, half as fast at Max (never under a tenth). Stronger: part of each hit taken back, 30 % at Max, and felt: the belly and chest shake with it (how much: Laughs and Coughs), with a grunt (Effort Sound) and a short rumble. Off: neither."},
        {CAMERA, "Camera Effects", "A gentle camera sway while running or walking out of breath (from Chubby 3), aim sway after running, dizzy when winded."},
        {SWEAT, "Sweat", "Visible sweat after effort and in the midday heat."},
        {BIKES, "Bicycles", "Bicycles slower (which: bike.models in effects.ini)."},
        {HEAT, "Midday Heat", "Breath and stamina go faster in the middle of the day."},
        {STRAIN, "Heat Strain", "From High 1, running long in the midday heat makes them too hot to hurry: a few seconds of walking only, to cool off. Needs Midday Heat on."},
    };
    static const Row kBuffs[] = {
        {FOOTING, "Steady Footing", "Not knocked down by bumps (Chubby 1), objects (High 1) and punches (High 3)."},
        {MELEE, "Heavy Hits", "Punches and melee hits do more damage."},
        {WIND, "Second Wind", "After about 30 s of sprinting (or swimming), breath comes back to 40 % used and the debuffs are halved for a minute; the next one 5 minutes after that at the earliest. Off: never."},
        {BODYCHECK, "Body Check", "From High 1, sprinting into people knocks them over."},
        {REST, "Rest Spots", "Sitting on a bench or chair brings breath back three times faster and dries the sweat."},
    };
    static const Row kMore[] = {
        {COMPANION, "Companion", "The other character, when around, walks and runs slower at their own stage."},
        {NOTICES, "Tier Notices", "A short notice when the effects move up or down a tier (Chubby, High, Max)."},
    };
    static const Row kNew[] = {
        {CATCH, "Catch Breath", "From Chubby 1, out of breath and standing still: a resting idle, a different one each time, until breath is back, which counts as rest. Walk off at any moment."},
        {GROUND, "Ground Rests", "Catch Breath now and then sits or (High 4 on) lies down on the ground, never in a fight, when there is a long rest ahead. Off: standing only."},
        {GAIT, "Heavy Gait", "A limp after a hard landing (Limp Strength) and, if you want it, a hurt look from High 1 while sore, out of breath or too hot (Constant Hurt Look)."},
        {COMA, "Food Coma", "After a big meal (eating seen, or Tools > Big Meal): sway, slower, no sprinting for a while; longer the heavier."},
    };
    auto rows = [&](const Row* r, size_t n) {
        for (size_t i = 0; i < n; ++i)
            saved.push_back(g_api->add_toggle(c, page, r[i].label, r[i].desc, g_group[r[i].g] ? 1 : 0, onGroup, reinterpret_cast<void*>(intptr_t(r[i].g))));
    };
    rows(kRows, sizeof kRows / sizeof kRows[0]);
    g_api->add_header(c, page, "Buffs");
    rows(kBuffs, sizeof kBuffs / sizeof kBuffs[0]);
    g_api->add_header(c, page, "More");
    rows(kMore, sizeof kMore / sizeof kMore[0]);
    g_api->add_header(c, page, "Moving Body");
    saved.push_back(g_api->add_int(c, page, "Belly Breathing", "Percent. From Chubby 1 the belly moves with each breath: slow at rest, heaving when out of breath. 0: off.", g_breathing, 0, 300, 10, "%d%%", onBreathing, nullptr));
    saved.push_back(g_api->add_int(c, page, "Chest Breathing", "Percent. From Chubby 1 the rib cage rises and widens with each breath, and the clothes over it. 0: off.", g_chestAir, 0, 300, 10, "%d%%", onChestAir, nullptr));
    saved.push_back(g_api->add_int(c, page, "Waddle", "Percent. The body leans over the leg that carries, in step with the feet; more with every stage, less while running. 0: off.", g_waddle, 0, 300, 10, "%d%%", onWaddle, nullptr));
    saved.push_back(g_api->add_int(c, page, "Heavy Posture", "Percent. From High 1 on, leaning back to carry the belly; from Chubby 1, sinking forward when out of breath. 0: off.", g_posture, 0, 300, 10, "%d%%", onPosture, nullptr));
    saved.push_back(g_api->add_int(c, page, "Impact Ripple", "Percent. Hits, landings and body checks shake the soft body the way they push it. 0: off.", g_ripple, 0, 300, 10, "%d%%", onRipple, nullptr));
    saved.push_back(g_api->add_int(c, page, "Vehicle Dip", "Percent. Cars and bikes dip once at your seat as you get in, and a little as you get out; nothing while driving. 0: off.", g_dip, 0, 300, 10, "%d%%", onDip, nullptr));
    saved.push_back(g_api->add_float(c, page, "Dip Timing", "Seconds from reaching the vehicle, getting in, to the dip. If they sit down sooner, it comes then.", g_dipDelay, 0.f, 5.f, 0.1f, "%.1f s", onDipDelay, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Hair Follows Lean", "The waddle, posture and limp also go into what the game works hair and loose cloth out from. Off: as in 0.31.0.", 1, onLeanCopies, nullptr));
    g_api->add_header(c, page, "Weight in Every Movement");
    g_api->add_info(c, page, "Feet, Back and Thighs", "How sore the feet and back are, and how chafed the thighs. Sitting eases the first a little, rest or a swim the second, a night's sleep takes both.", txtSore, nullptr);
    {
        struct Dial { const char *label, *desc; int* v; int most; };
        static const Dial kDials[] = {
            {"Momentum", "Percent. The weight comes after: the torso hangs back as they set off, goes on as they stop, swings out of turns and settles slowly; a hard stop from a run is caught with a second lurch. A slightly slower start. 0: off.", &g_momentum, 300},
            {"Heavy Steps", "Percent. Every foot that comes down sends a ripple through the body: small walking, larger running. Needs Impact Ripple above 0. 0: off.", &g_stepKnock, 300},
            {"Skin Sounds", "Percent. How loud the skin claps, once for each foot that lands: soft when walking, clear when running, louder with every stage, duller under clothes, louder with sweat. 0: off.", &g_skin, 300},
            {"Step Timing", "Milliseconds. How long before the foot lands the clap is asked for, as Windows needs a moment to start it. Claps late: higher. Claps early: lower.", &g_stepEarly, 200},
            {"Step Rumble", "Percent. The controller feels the steps while running and on stairs. 0: off.", &g_rumble, 100},
            {"Dancing and Shifting", "Percent. Dancing, or going from one leg to the other on the spot: hips, back and belly go with it. Needs Waddle above 0. 0: off.", &g_dance, 300},
            {"Sweat Buildup", "Percent. How fast sweat comes with effort and heat; how much there can be stays the same. 100: all of it in about 3 seconds. 10: about half a minute of steady effort. 0: no new sweat. Needs Sweat on.", &g_sweatBy, 300},
            {"Tired of Standing", "Percent. After a minute or two on the spot (sooner the heavier) they shift from leg to leg further and further, sink forward, breathe harder, put hands to the back and sigh, and the feet get sore, until they sit or lean. The movement needs Waddle above 0. 0: off.", &g_standBy, 300},
            {"Stairs and Slopes", "Percent. Up: slow, short of breath, bent into it, heaved over each step, hands on the thighs. Down: careful, leaning back, dropping onto each step. 0: off.", &g_stairs, 200},
            {"Soft Sitting", "Percent. On a seat hips, butt and thighs are pressed flat and wide; they wobble until they settle, and again with every bump, bend and brake in a vehicle. 0: off.", &g_settle, 300},
            {"Belly on the Lap", "Percent. Sitting, the belly rests on the thighs instead of sinking into them: lifted, flattened from below, pushed ahead and wide. The larger it is the more. Needs Body Physics for the belly. 0: off.", &g_lap, 200},
            {"Soft Touch", "Percent. Belly, hips and butt give way under a hand that lies on them, swell around it and spring back. Softer with every stage. Needs Hands Follow the Body. Belly Type (Body in Motion) goes on top of this. 0: off.", &g_give, 300},
            {"Arms at the Sides", "Percent. An arm that lies against the waist or the side of the belly presses in, and its own soft part flattens. 0: off.", &g_bySides, 200},
            {"Arms Into the Belly", "Percent. The upper arm and the forearm each sink into the belly and the waist where they lie against them, front and sides, aiming too: the arm stays where the game has it and the body gives way, up to 3.5 cm at the first stages and 11 at Max. Above 0 it takes over the arm's dent from Arms at the Sides. 0: off.", &g_byFore, 200},
            {"Chest on the Belly", "Percent. Breasts rest on a belly that reaches up to them instead of sinking into it. They also stay out of counters, tables and walls: leaning over one they lie on it. 0: off.", &g_byChest, 200},
            {"Arms Against the Chest", "Percent. Upper arms, forearms and hands press breasts aside and a little flatter instead of going through them: arms crossed, on the phone, holding something, at the wheel. 0: off.", &g_byArms, 200},
            {"Thighs Together", "Percent. Thick thighs press each other out as they pass with every step. 0: off.", &g_byLegs, 300},
            {"Belly Against Things", "Percent. Close in front of a wall, a counter or a table the belly is pressed flat and wide instead of going through. Not with a weapon or phone in the hand. 0: off.", &g_byWall, 200},
            {"Landing Squash", "Percent. Coming down from a jump or a drop, belly, chest and hips are pressed down and wide, then bounce back. 0: off.", &g_landing, 300},
            {"Soft Upper Arms", "Percent. With an arm raised or held out, its soft underside hangs a little. Needs Body Physics. 0: off.", &g_softArms, 300},
            {"Seats and Walls Behind", "Percent. Back, hips and butt are pressed flat by a seat's back, armrests, and walls they lean on or stand against. 0: off.", &g_byBack, 200},
            {"Bounce", "Percent. How far belly, breasts and butt swing and bounce, on top of what the stage gives: a lighter stage has less of it. 150: about what High 2 has, at Chubby 4. Needs Body Physics.", &g_byBounce, 300},
            {"Physics by Stage", "Percent. How the swing and the step ripples grow from Chubby 1 to Max. 0: in a straight line, so the Chubby stages have little of it. 100: Chubby 4 swings about as far as High 2 did before. 200: more still. Max stays as it is. Needs Body Physics.", &g_byCurve, 200},
            {"Falls with Gravity", "Percent. Bent far over, lying down or tumbling after a fall, belly and breasts go where down is: ahead when bent over, to the side on the side, flat and apart on the back, and they come to rest on the ground. 0: off.", &g_byFall, 300},
            {"Lying Down", "Percent. On the ground or a bed the side they lie on flattens, and belly and hips settle to the sides. 0: off.", &g_byLie, 200},
            {"Belly on the Wheel", "Percent. At the wheel of a car a belly that reaches it is pressed in by its lower edge. 0: off.", &g_byWheel, 200},
            {"Brushing Past People", "Percent. The belly and sides give way where somebody stands against them. 0: off.", &g_byPeople, 200},
            {"Belly Folds", "Percent. A crease over the belly, with a roll above and below it, when they sit or bend. 0: off.", &g_byFold, 300},
            {"Getting Up", "Percent. Getting up from a seat or the ground, and after a climb: a heave, a slow first step, a few heavy breaths. 0: off.", &g_effort, 200},
            {"Sore Feet and Back", "Percent. Jogging, running and standing long make feet and back sore (walking doesn't): a slow hobble, bent, a hand on the back. A few minutes on a seat end the hobble; only sleep takes all of it. More also builds it up faster. 0: off.", &g_soreBy, 200},
            {"Chafing", "Percent. Walking rubs the thighs, about three times as fast when hot or sweaty: legs apart, a slow waddle. Rest eases it slowly, a swim quickly, sleep all of it. More also builds it up faster. 0: off.", &g_chafeBy, 200},
            {"Hiccups", "Percent. After eating until quite full: hiccups for a minute, and slower steps. Needs Calories and Weight. 0: off.", &g_hiccup, 200},
            {"Loud Sneaking", "Percent. Crouched and moving, heavy steps and breath give them away: louder skin claps, more panting when winded, and somebody standing near turns to look. More with every stage and the less breath is left. "
                              "The game has no way to make them louder to its guards, so nobody is alerted by it. 0: off.", &g_sneak, 200},
            {"Full Belly Weight", "Percent. From half full on, a full belly is carried: leaning back, a wider and slower walk, shorter breaths, and the belly itself is firmer until it is digested. Needs Calories and Weight. 0: off.", &g_fullBy, 200},
        };
        for (const Dial& d : kDials)
            saved.push_back(g_api->add_int(c, page, d.label, d.desc, *d.v, 0, d.most, 10, "%d%%", [](void* u, int32_t v) { *static_cast<int*>(u) = std::max(0, std::min(300, v)); }, d.v));
        for (int w : {LUCIA, JASON}) {  // (0.73.0) Belly Type: its own callback, as it goes below 0
            char label[48];
            snprintf(label, sizeof label, "%s: Belly Type", whoName(w));
            saved.push_back(g_api->add_int(c, page, label, "Percent. Above 0, firm and round: a shorter, quicker swing that stops sooner, less hanging when bent over, a hand sinks in less, and at rest "
                                           "the lower belly sits a little higher and rounder. Below 0, soft and hanging: a slow, wide swing that rolls on, more hanging, a hand sinks deep, and at rest "
                                           "the lower belly sits a little lower. Stuffed, it still goes taut. 0: off. On top of the belly sliders in Body Shapes (Belly Under there stays the same). "
                                           "Needs Body Physics.", 0, -100, 100, 10, "%d%%", [](void* u, int32_t v) {
                const int w = int(reinterpret_cast<intptr_t>(u)) == JASON ? 0 : 1, to = std::max(-100, std::min(100, int(v)));
                const float was = cfit::g_bellyWant[w].exchange(to / 100.f, std::memory_order_relaxed);
                if (was != to / 100.f) logf("belly type: %s %+d%% (the swing at once, eased; the shape at rest over 2.5 s)", whoName(w), to);
            }, reinterpret_cast<void*>(intptr_t(w))));
        }
        saved.push_back(g_api->add_int(c, page, "Effort Sound", "A sound as they heave themselves up. Pick it by ear (each value plays when chosen). 0: none.", g_effortSound, 0, 8, 1, "%d", [](void*, int32_t v) {
            g_effortSound = std::max(0, std::min(8, v));
            const Ped me = PLAYER::PLAYER_PED_ID();
            if (g_effortSound > 0 && alive(me)) AUDIO::PLAY_PAIN(me, g_effortSound, 0.f, FALSE, FALSE);
        }, nullptr));
    }
    g_api->add_header(c, page, "Face");
    saved.push_back(g_api->add_toggle(c, page, "Double Chin Looking Down", "Looking down pushes up a double chin, more with every stage. Off: the chin only goes by the stage.", 1, [](void*, int32_t v) { cfit::g_chinOn.store(v != 0); }, nullptr));
    // (0.73.67) how much
    saved.push_back(g_api->add_int(c, page, "Double Chin Strength", "Percent. How far looking down pushes the double chin up. 100: all of the chin shape when she looks right down; above 100 more than that. 0: off.", cfit::g_chinBy.load(), 0, 400, 10, "%d%%",
                                   [](void*, int32_t v) { cfit::g_chinBy.store(std::max(0, std::min(400, v))); }, nullptr));
    g_api->add_header(c, page, "Walls");
    saved.push_back(g_api->add_toggle(c, page, "Belly Reaches Walls", "Walking slowly up to a wall, a counter or a table, the body may get as near as the belly allows, so that it really touches. Off: the game's own distance. How deep: Belly Against Things.", 1, [](void*, int32_t v) { g_nearWalls = v != 0; }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Wall Leaning", "Out of breath near a flat wall, they lean on it instead of the other idles. Walk off at any time. Needs Catch Breath. Try it: Tools > Lean on Wall.", 1, [](void*, int32_t v) { g_wall = v != 0; }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Lean When Idle", "Seconds of standing still beside a wall after which they lean on it though not out of breath. 0: never.", g_wallIdle, 0, 120, 5, "%d s", [](void*, int32_t v) { g_wallIdle = std::max(0, std::min(120, int(v))); }, nullptr));
    saved.push_back(g_api->add_float(c, page, "Wall Distance", "Metres from the wall to the middle of the body. Less if they lean on air, more if they sink into it.", g_wallGap, 0.1f, 0.8f, 0.01f, "%.2f m", [](void*, float v) { g_wallGap = std::max(0.1f, std::min(0.8f, v)); }, nullptr));
    g_api->add_header(c, page, "Photo Mode");
    saved.push_back(g_api->add_toggle(c, page, "Still in Photo Mode", "While the game's time stands (photo mode, pause) breathing, jiggle and every other movement of this mod stand still too. Off: they go on.", 1, [](void*, int32_t v) { cfit::g_photoStill.store(v != 0); }, nullptr));
    g_api->add_header(c, page, "Riskier");
    rows(kNew, sizeof kNew / sizeof kNew[0]);
    saved.push_back(g_api->add_int(c, page, "Panting Sound", "A breath sound while out of breath: the game's voice lines have no known names, so pick one by ear "
                                   "(each value plays when chosen). 0: none.", g_pant, 0, 8, 1, "%d", onPant, nullptr));
    saved.push_back(g_api->add_int(c, page, "Limp Strength", "Percent. How strong the limp after a hard landing is: the lean and the uneven steps. 0: none (a few seconds of walking only "
                                   "stay). Needs Heavy Gait on.", g_limp, 0, 200, 10, "%d%%", onLimp, nullptr));
    // (was Heavy Gait Strength until 0.30.6: taken for the limp's)
    saved.push_back(g_api->add_int(c, page, "Constant Hurt Look", "Percent, from High 1 on. Above 0 the character looks hurt while she walks sore, out of breath or too hot, the more the worse it is "
                                   "and the heavier she is; fine again, it goes. Never in a fight or while wanted. It has nothing to do with the limp. 0: off. Needs Heavy Gait on.", g_gait, 0, 100, 5, "%d%%", onGait, nullptr));
    saved.push_back(g_api->add_int(c, page, "Food Coma Stagger", "Percent. Low: a light sway; high: reeling like a drunk. The game's walk changes in steps (tipsy, slightly drunk, drunk, smashed), so small changes may not show. "
                                   "Use Tools > Big Meal and change it while it lasts.", g_stagger, 0, 100, 2, "%d%%", onStagger, nullptr));
    static const char* names[kStages + 1];
    names[0] = "Real Stage";
    for (int i = 0; i < kStages; ++i) names[i + 1] = kStageName[i];
    g_api->add_list(c, page, "Test Stage", "The debuffs and buffs of the stage picked here, with the body and the weight as they are. Not saved; Real Stage: back to the real one. Needs Effects on (Movement and Strength).", names, kStages + 1, 0, onTest, nullptr);
    for (KeroItem i : saved) g_api->item_set_saved(c, i, 1);
}

}  // namespace fx
