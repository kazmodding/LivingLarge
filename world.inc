// Living Large: water, laughs and coughs, furniture, crowds, sticky seats (0.49.0), inside namespace fx, after shelf.inc. The springs themselves are in living_large.cpp
// (cfit::g_float, g_stick); here is when, and how much.
int g_waterBy = 100, g_laughBy = 100, g_furnBy = 100, g_crowdBy = 100, g_stickBy = 100;

// ---- water: what is under it floats up and drifts; jumping in throws more of it about
struct Water { float in = 0, vz = 0; bool was = false; double at = -100, dryAt = -100; } g_water;
void splash(const Vector3& at, float size) {  // the game's own, if this build has one of these names (they are tried once each, and logged)
    constexpr uint32_t kCore = 0xC27BFEA1u;  // "core" (Kerosene's sandbox.cpp has these calls from tests in the game)
    static const char* const kNames[] = {"water_splash_ped_in", "water_splash_ped", "water_splash_ped_out"};
    if (!STREAMING::HAS_NAMED_PTFX_ASSET_LOADED(kCore)) { STREAMING::REQUEST_NAMED_PTFX_ASSET(kCore); return; }
    static int told = 0;
    for (const char* name : kNames) {
        GRAPHICS::USE_PARTICLE_FX_ASSET(int(kCore));
        const int ok = vh::invoke<int>(0xAEF262DAD70A4BA1ull, int(cfit::joaat(name)), at, Vector3{}, size, FALSE, FALSE, FALSE, FALSE, 0);
        if (told < 6) ++told, logf("water: %s: the game says %d", name, ok);
        if (ok) return;
    }
}
void waterTick(const Ped& me, float dt, const Vector3& here, bool foot, bool special, bool swim, float part) {
    Water& w = g_water;
    static float lastZ = 0;
    static double asked = 0;
    static bool wet = false;
    const float vz = dt > 0.001f ? (here.z - lastZ) / dt : 0.f;
    lastZ = here.z;
    if (std::fabs(vz) < 60.f) w.vz += (vz - w.vz) * std::min(1.f, dt / 0.08f);
    if (g_now >= asked) asked = g_now + 0.1, wet = swim || (foot && ENTITY::IS_ENTITY_IN_WATER(me));
    float to = 0;
    if (wet && g_waterBy > 0 && part > 0 && !special) {
        to = 1.f;
        if (!swim) { const float l = ENTITY::GET_ENTITY_SUBMERGED_LEVEL(me); to = std::isfinite(l) ? Mood::to01((l - 0.45f) / 0.30f) : 0.f; }  // (wading: from the hips up)
    }
    w.in += (to - w.in) * (1.f - std::exp(-dt / 0.35f));
    cfit::g_float.store(w.in < 0.004f ? 0.f : w.in * (0.35f + 0.65f * part) * std::min(2.f, g_waterBy / 100.f), std::memory_order_relaxed);
    if (wet && !w.was) {
        const float fell = std::max(0.f, -w.vz);
        if (g_waterBy > 0 && part > 0 && !special && g_now - w.dryAt > 0.8 && fell > 1.8f) {
            const float by = Mood::to01((fell - 1.8f) / 6.f) * (0.4f + 0.6f * part) * std::min(1.5f, g_waterBy / 100.f);
            splash(vec3(here.x, here.y, here.z - 0.2f), 1.0f + 1.6f * by);
            shake(0, 0, 1.f, 0.8f + 1.6f * by);  // (the water stops it from below)
            if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 200, int(80.f + 150.f * std::min(1.f, by)));
            if (on(CAMERA)) CAM::SHAKE_GAMEPLAY_CAM(shakeId(), 0.04f + 0.08f * by);
            if (fell > 3.5f) snicker(me, here, Ped{}, 0.7f, 0.9);
            logf("water: in at %.1f m/s, splash %.2f", fell, by), acted("Floating in Water");
        }
        w.at = g_now;
    }
    if (!wet && w.was) w.dryAt = g_now;
    w.was = wet;
}

// ---- laughs, coughs, a fright: the belly shakes with them
void jiggle(float x, float y, float z, float v) {  // from the belly: the rest gets a third of it
    v *= 1.5f * g_ripple / 100.f;
    if (v > 0.01f) cfit::knock(x * v, y * v, z * v, 0.33f);
}
struct Quake {
    enum Kind { NONE, LAUGH, COUGH, FRIGHT } kind = NONE;
    int left = 0, all = 1;
    double next = 0, from = 0, calm = 0;
    float tilt = 0, way[2] = {0, 0};
} g_quake;
double g_quakeAsk = -1;
int g_quakeWhat = 0;
void quake(Quake::Kind kind, double wait, const char* why, float x = 0, float y = 0) {
    Quake& q = g_quake;
    if (g_laughBy <= 0 || q.left > 0 || g_now < q.calm) return;
    q.kind = kind, q.all = q.left = kind == Quake::LAUGH ? 7 + int(rnd01() * 5.f) : kind == Quake::COUGH ? 2 + int(rnd01() * 2.f) : 5;
    q.next = q.from = g_now + wait, q.way[0] = x, q.way[1] = y, q.calm = g_now + wait + 8.0;
    static int told = 0;
    acted("Laughs and Coughs");
    if (told++ < 40) logf("wobble: %s: %s", kind == Quake::LAUGH ? "a laugh" : kind == Quake::COUGH ? "a cough" : "a fright", why);
}
void nearMiss(const Ped& me, const Vector3& here) {
    static double next = 0, again = 0;
    if (g_now < next || g_now < again) return;
    next = g_now + 0.12;
    alignas(16) uint64_t buf[8] = {};
    PED::GET_PED_NEARBY_VEHICLES(me, reinterpret_cast<Any>(buf));  // (the same kind of list as the people's)
    const uint64_t arr = buf[0];
    if (!there(arr, 0x30)) return;
    const uint64_t* q = reinterpret_cast<const uint64_t*>(arr);
    const uint64_t count = q[2];
    if (count == 0 || count > 512 || !there(arr + 0x28, size_t(count) * 16)) return;
    for (uint64_t i = 0; i < count && i < 12; ++i) {
        Vehicle v;
        v.a = q[5 + i * 2], v.b = q[6 + i * 2];
        if (!alive(v) || !ENTITY::IS_ENTITY_A_VEHICLE(v)) continue;
        const Vector3 p = ENTITY::GET_ENTITY_COORDS(v, FALSE);
        const float dx = here.x - p.x, dy = here.y - p.y, d = std::sqrt(dx * dx + dy * dy);
        if (d > 6.f || std::fabs(here.z - p.z) > 2.f || ENTITY::GET_ENTITY_SPEED(v) < 8.f) continue;
        const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
        const float side = std::fabs(dx * f.y - dy * f.x), along = std::fabs(dx * f.x + dy * f.y);
        if (side > 2.3f || along > 3.5f) continue;
        again = g_now + 15.0;
        g_quake.left = 0, g_quake.calm = 0;
        quake(Quake::FRIGHT, 0.0, "a car just missed them", dx / std::max(0.1f, d), dy / std::max(0.1f, d));
        if (g_run.breath < 80.f) g_run.breath = std::min(80.f, g_run.breath + 5.f);
        if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 160, 150);
        return;
    }
}
void quakeTick(const Ped& me, int who, float dt, const Vector3& here, bool foot, bool special, bool swim, float speed, float part) {
    Quake& q = g_quake;
    if (g_quakeAsk > 0) { q.left = 0, q.calm = 0; if (g_now - g_quakeAsk < 2.0) quake(Quake::Kind(g_quakeWhat), 0.0, "Try It"); g_quakeAsk = -1; }
    if (g_laughBy <= 0 || part <= 0 || special || swim) { q.left = 0; q.tilt *= std::exp(-dt / 0.1f), g_quakeTilt = std::fabs(q.tilt) < 0.0005f ? 0.f : q.tilt; return; }
    const bool calm = g_now >= g_run.fightUntil;
    if (foot && calm) nearMiss(me, here);
    // a cough: the breath coming back, or a bite too many with none left
    static double cough = -1;
    static float was = 0;
    if (cough < 0) cough = g_now + 10.0;
    if (g_now >= cough && calm && speed < 1.5f && ((g_run.breath > 55.f && g_run.breath < was) || (g_run.breath > 60.f && foot && eating(me))))
        quake(Quake::COUGH, 0.0, "short of breath"), cough = g_now + (22.0 + 30.0 * rnd01());
    was = g_run.breath;
    // a laugh: somebody said something kind or funny to them and the mood is good
    static const char* heard = nullptr;
    const char* line = g_line[0].text && g_now >= g_line[0].from ? g_line[0].text : nullptr;
    if (line != heard) {
        heard = line;
        if (line && calm && speed < 4.f && rnd01() < Mood::to01((g_kept[moodWho(who)].mood - 45.f) / 40.f) * 0.75f) quake(Quake::LAUGH, 0.9, "a good mood, and somebody said something");
    }
    // speaking (the game's own lines): the belly goes along a little
    static double ask = 0, say = 0;
    static bool speaks = false;
    if (g_now >= ask) ask = g_now + 0.15, speaks = AUDIO::IS_ANY_SPEECH_PLAYING(me) != FALSE;
    static double talks = -1;
    static bool trust = true;
    if (!speaks) talks = -1; else if (talks < 0) talks = g_now;
    if (trust && talks > 0 && g_now - talks > 40.0) trust = false, logf("wobble: the game says they never stop speaking: left alone");  // (an answer that means something else)
    speaks = speaks && trust;
    if (speaks && q.left == 0 && g_now >= say) say = g_now + 0.19 + 0.20 * rnd01(), jiggle(0, 0.4f, rnd01() < 0.5f ? -1.f : 1.f, (0.10f + 0.14f * rnd01()) * (0.4f + 0.6f * part) * std::min(2.f, g_laughBy / 100.f));
    float want = 0;
    const float by = (0.45f + 0.55f * part) * std::min(2.5f, g_laughBy / 100.f);
    if (q.left > 0 && g_now >= q.next) {
        const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
        const float done = 1.f - float(q.left) / float(q.all);
        if (q.kind == Quake::LAUGH) jiggle(f.x * 0.45f, f.y * 0.45f, q.left % 2 ? -1.f : 0.9f, 0.44f * by * (0.6f + 0.4f * std::sin(3.14159f * (0.15f + 0.8f * done)))), q.next = g_now + 0.17 + 0.05 * rnd01();
        else if (q.kind == Quake::COUGH) jiggle(f.x * 0.7f, f.y * 0.7f, -0.8f, 0.78f * by * (1.f - 0.3f * done)), q.next = g_now + 0.42 + 0.16 * rnd01();
        else {
            const float sgn = q.left % 2 ? 1.f : -1.f;
            jiggle(q.way[0] * sgn, q.way[1] * sgn, 0.5f * sgn, (q.left == q.all ? 1.0f : 0.50f * (1.f - done)) * by), q.next = g_now + 0.13;
        }
        if (--q.left == 0) q.calm = g_now + (q.kind == Quake::LAUGH ? 25.0 : 8.0);
        q.from = g_now;
    }
    if (q.kind != Quake::NONE && g_now >= q.from) {  // the shoulders go with it: forward at once, back more slowly
        const float t = float(g_now - q.from);
        if (q.kind == Quake::COUGH) want = 0.13f * std::exp(-t / 0.16f);
        else if (q.kind == Quake::LAUGH) want = q.left > 0 ? 0.035f + 0.030f * std::exp(-t / 0.07f) : 0.035f * std::exp(-t / 0.4f);
        else want = -0.07f * std::exp(-t / 0.35f);
        if (t > 2.5f && q.left == 0) q.kind = Quake::NONE;
    }
    q.tilt += (want * std::min(1.5f, g_laughBy / 100.f) - q.tilt) * (1.f - std::exp(-dt / 0.055f));
    g_quakeTilt = std::fabs(q.tilt) < 0.0005f ? 0.f : q.tilt;
}

// ---- furniture: it creaks as they sit down and get up, a loose chair is pushed back, and a flimsy one may give way
// (0.73.52) Tied to what they do (the user: furniture "does not really seem that interesting"): one creak as they drop onto the seat,
// more likely the heavier; getting up, a loose chair is pushed back a little and scrapes, or the seat creaks once more. No creaks on a
// timer while they sit any more. A seat that will give way groans first, about five seconds, with a line on the screen: up in time, it holds.
struct Chair { uint64_t key = 0; Entity e; double since = -1, creak = -1, gives = -1, sitOn = -1; int warned = 0, kind = 0; bool looked = false, lined = false; float was[3] = {}; } g_chair;
struct Scoot { Entity e; double at = -1; float was[2] = {}; bool creak = false; } g_scoot;  // (0.73.52) a chair pushed back as they got up
constexpr double kChairWarn = 5.0;  // seconds of groaning before a seat gives way
double g_chairAsk = -1, g_chairCalm = 0;
// What kind of seat (0.52.0): 0 none that may break, 1 a flimsy chair or a stool, 2 a sturdier chair, 3 a bench. Sofas, loungers and beds never do
int seatKind(uint64_t key) {
    static const char* const kWeak[] = {
        "prop_am_chair_camping_01a", "prop_am_chair_camping_02a", "prop_am_chair_canvas_01a", "prop_am_chair_dated_01a", "prop_am_chair_dated_01b", "prop_am_chair_dated_02b",
        "prop_am_chair_deck_01a", "prop_am_chair_fold_01a", "prop_am_chair_plastic_01a", "prop_am_chair_plastic_01b", "prop_am_chair_plastic_02a", "prop_am_chair_plastic_03a",
        "prop_am_chair_plastic_03b", "prop_am_chair_plastic_04a", "prop_am_chair_plastic_04b", "prop_am_chair_plastic_05a", "prop_am_chair_plastic_06a", "prop_am_chair_plastic_06b",
        "prop_am_chair_plastic_07a", "prop_am_chair_plastic_08a", "prop_am_chair_stool_01a", "prop_am_chair_stool_02a", "prop_am_chair_stool_03a", "prop_am_chair_stool_04a",
        "prop_am_chair_stool_05a", "prop_am_chair_stool_06a", "prop_am_chair_stool_08a", "prop_am_chair_stool_10a", "prop_am_chair_stool_11a", "prop_am_chair_stool_12a",
        "prop_am_chair_stool_14a", "prop_am_chair_stool_16a", "prop_am_chair_stool_16b", "prop_am_chair_stool_17a", "prop_am_chair_stool_17b", "prop_am_chair_stool_19a",
        "prop_am_chair_stool_20a", "prop_am_chair_stool_22a", "prop_am_chair_stool_23a", "prop_am_chair_stool_24a", "prop_am_chair_stool_35a", "prop_am_chair_stool_37a",
        "prop_am_chair_stool_38a", "prop_am_chair_stool_42a", "prop_am_chair_stool_44a", "prop_am_chair_stool_48a", "prop_am_chair_stool_49a", "prop_am_chair_wicker_01a",
        "prop_am_chair_wicker_01b", "prop_am_chair_wicker_02a", "prop_am_chair_wicker_02b", "prop_am_chair_wicker_02c", "prop_am_chair_wicker_03a", "prop_am_chair_wicker_04a",
        "prop_am_chair_wicker_05b", "prop_am_chair_wicker_05c", "prop_am_chair_wicker_06a", "prop_am_chair_wicker_08a", "prop_am_chair_wicker_08b", "prop_am_chair_wicker_09a",
        "prop_am_evac_chair_01a", "prop_am_rub_chair_plastic_01a"};
    static const char* const kSturdy[] = {
        "prop_am_chair_arm_06a", "prop_am_chair_arm_10a", "prop_am_chair_arm_11a", "prop_am_chair_arm_14a", "prop_am_chair_arm_14a_worn", "prop_am_chair_arm_14b", "prop_am_chair_arm_15a",
        "prop_am_chair_arm_19a", "prop_am_chair_arm_20a", "prop_am_chair_leather_02a", "prop_am_chair_metal_01a", "prop_am_chair_metal_01b", "prop_am_chair_metal_01c",
        "prop_am_chair_metal_02a", "prop_am_chair_metal_02b", "prop_am_chair_metal_03a", "prop_am_chair_metal_04a", "prop_am_chair_metal_06a", "prop_am_chair_metal_08a",
        "prop_am_chair_metal_09a", "prop_am_chair_metal_09b", "prop_am_chair_metal_11a", "prop_am_chair_metal_12a", "prop_am_chair_metal_13a", "prop_am_chair_metal_15a",
        "prop_am_chair_metal_15b", "prop_am_chair_metal_18a", "prop_am_chair_metalpatio_01a", "prop_am_chair_modern_01a", "prop_am_chair_modern_04a", "prop_am_chair_modern_05a",
        "prop_am_chair_modern_06a", "prop_am_chair_modern_07a", "prop_am_chair_modern_09a", "prop_am_chair_modern_14a", "prop_am_chair_modern_14b", "prop_am_chair_modern_21a",
        "prop_am_chair_modern_30a", "prop_am_chair_modern_33a", "prop_am_chair_modern_41a", "prop_am_chair_modern_41b", "prop_am_chair_office_01a", "prop_am_chair_office_01b",
        "prop_am_chair_office_03a", "prop_am_chair_office_04a", "prop_am_chair_office_06a", "prop_am_chair_office_07a", "prop_am_chair_office_08a", "prop_am_chair_office_09a",
        "prop_am_chair_office_sn42_01a", "prop_am_chair_ornate_01a", "prop_am_chair_ornate_01b", "prop_am_chair_rocking_01a", "prop_am_chair_wood_01a", "prop_am_chair_wood_02a",
        "prop_am_chair_wood_03a", "prop_am_chair_wood_04a", "prop_am_chair_wood_04b", "prop_am_chair_wood_06a", "prop_am_chair_wood_07a", "prop_am_chair_wood_07b", "prop_am_chair_wood_08a",
        "prop_am_chair_wood_08b", "prop_am_chair_wood_09a", "prop_am_chair_wood_15b", "prop_am_chair_wood_17a", "prop_am_chair_wood_18a", "prop_am_chair_wood_20a", "prop_am_chair_wood_21a",
        "prop_am_rub_chair_arm_01a"};
    static const char* const kBench[] = {
        "prop_am_bench_01a", "prop_am_bench_01b", "prop_am_bench_02a", "prop_am_bench_03b", "prop_am_bench_04a", "prop_am_bench_05a", "prop_am_bench_06a", "prop_am_bench_09a",
        "prop_am_bench_09b", "prop_am_bench_11a", "prop_am_bench_12a", "prop_am_bench_14a", "prop_am_bench_15b", "prop_am_bench_21a", "prop_am_bench_25b", "prop_am_bench_27a",
        "prop_am_bench_28a", "prop_am_bench_31a", "prop_am_bench_garden_01a", "prop_am_bench_garden_02a", "prop_am_bench_int_02b", "prop_am_bench_int_03a", "prop_am_bench_int_04a",
        "prop_am_bench_int_04b", "prop_am_bench_wait_03a", "prop_am_bench_wait_03b", "prop_am_bench_wood_01b", "prop_am_bench_wood_03a"};
    static std::map<uint64_t, int> all;
    if (all.empty()) {
        for (const char* n : kBench) all[g_api->model_key(C(), n)] = 3;
        for (const char* n : kSturdy) all[g_api->model_key(C(), n)] = 2;
        for (const char* n : kWeak) all[g_api->model_key(C(), n)] = 1;
        all.erase(0);
    }
    const auto it = key ? all.find(key) : all.end();
    return it != all.end() ? it->second : 0;
}
int g_breaks = 1;
const char* const kBreakable[] = {"Flimsy Chairs and Stools", "All Chairs and Stools", "Chairs, Stools, Benches"};
// ---- homes: learnt when they sleep somewhere indoors, or by the menu. No seat within 25 metres of one breaks
struct Home { float x, y, z; };
std::vector<Home> g_homes;
bool g_homeAsk = false, g_homeHere = false, g_indoors = false;
bool atHome() { return g_homeHere; }
void saveHomes() {
    std::ofstream f(wpath(g_dir + "homes.ini"), std::ios::trunc);
    if (!f) return;
    f << "# Living Large: where home is (x y z). No seat within 25 metres breaks. Written by the mod.\n";
    for (const Home& h : g_homes) f << h.x << " " << h.y << " " << h.z << "\n";
}
void homeTick(const Ped& me, const Vector3& here) {
    static bool read = false;
    if (!read) {
        read = true;
        std::ifstream f(wpath(g_dir + "homes.ini"));
        std::string line;
        while (std::getline(f, line)) if (Home h; sscanf(line.c_str(), "%f %f %f", &h.x, &h.y, &h.z) == 3 && g_homes.size() < 50) g_homes.push_back(h);
        logf("home: %d known", int(g_homes.size()));
    }
    static double next = 0;
    if (g_now < next && !g_homeAsk) return;
    next = g_now + 0.5;
    g_indoors = INTERIOR::GET_INTERIOR_FROM_ENTITY(me) != 0;
    g_homeHere = false;
    for (const Home& h : g_homes) if (std::hypot(h.x - here.x, h.y - here.y) < 25.f && std::fabs(h.z - here.z) < 10.f) g_homeHere = true;
    const bool slept = g_now - g_sleptAt < 60.0 && g_indoors;
    if ((slept || g_homeAsk) && !g_homeHere && g_homes.size() < 50) {
        g_homes.push_back({here.x, here.y, here.z}), saveHomes(), g_homeHere = true;
        logf("home: learnt at %.0f %.0f %.0f (%s)", here.x, here.y, here.z, slept ? "slept here" : "by the menu");
        if (g_homeAsk) notifyf("Living Large: this is home now: no seat breaks here");  // (asked: the answer, in Kerosene's box)
        else if (on(NOTICES)) newsf(news::TOAST, "Living Large: this is home now: no seat breaks here");
    } else if (g_homeAsk) notifyf("Living Large: this is home already");
    if (slept) g_sleptAt = -1e9;
    g_homeAsk = false;
}
void txtHome(void*, char* o, uint32_t n) { snprintf(o, n, g_homeHere ? "here (%d known)" : g_indoors ? "indoors, not home (%d known)" : "not here (%d known)", int(g_homes.size())); }
bool quietSeat();
bool mayBreak(int kind) { return kind > 0 && kind <= g_breaks + 1 && !quietSeat(); }
bool quietSeat() { return g_homeHere || (g_indoors && g_homes.empty()); }  // (0.52.1) at home no seat makes a sound either; indoors with no home known yet neither, as it may be home
bool under(const Ped& me, const Vector3& here, Entity* e) {  // what they sit on: straight down through the seat
    const int h = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(vec3(here.x, here.y, here.z + 0.15f), vec3(here.x, here.y, here.z - 0.9f), 1 | 16, me, 7);
    alignas(16) uint64_t hit[2] = {}, end[2] = {}, n[2] = {}, ent[2] = {};
    const uint32_t st = vh::invoke<uint32_t>(0xAEF704E212175383ull, h, hit, end, n, ent, FALSE);
    if (st != 2 || !(hit[0] & 0xFF)) return false;
    e->a = ent[0], e->b = ent[1];
    return alive(*e);
}
void scootTick() {  // (0.73.52) a chair pushed back: it scrapes if it moved; one fixed to the floor doesn't, and then the seat creaks instead
    Scoot& s = g_scoot;
    if (s.at < 0) return;
    if (!alive(s.e)) { s.at = -1; return; }
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(s.e, FALSE);
    const float moved = std::hypot(p.x - s.was[0], p.y - s.was[1]);
    static int told = 0;
    if (moved > 0.015f) {
        hear(SCRAPE), acted("Furniture Complains");
        if (told++ < 30) logf("furniture: the chair slides back as they get up (%.0f mm after %.2f s)", moved * 1000.f, g_now - s.at);
        s.at = -1;
    } else if (g_now - s.at > 0.5) {
        if (s.creak) hear(CREAK), acted("Furniture Complains");
        if (told++ < 30) logf("furniture: the chair stays put as they get up (fixed to the floor)");
        s.at = -1;
    }
}
void furnitureTick(const Ped& me, const Vector3& here, int who, bool may, float part) {
    Chair& c = g_chair;
    homeTick(me, here);
    scootTick();
    Run& r = g_run;
    const bool asked = g_chairAsk > 0 && g_now - g_chairAsk < 3.0;
    if (c.sitOn > 0) {  // it gave way a moment ago: down on the ground. Any step and they get up as after a rest there
        if (g_now < c.sitOn) return;
        if (c.kind && alive(c.e)) {  // one that is fixed to the ground wasn't kicked away: it sinks down behind them, crooked, as with its legs broken
            const Vector3 p = ENTITY::GET_ENTITY_COORDS(c.e, FALSE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
            if (std::fabs(p.x - c.was[0]) + std::fabs(p.y - c.was[1]) + std::fabs(p.z - c.was[2]) < 0.02f) {
                Vector3 t = ENTITY::GET_ENTITY_ROTATION(c.e, 2);
                t.x += 7.f, t.y += 9.f;
                ENTITY::FREEZE_ENTITY_POSITION(c.e, TRUE);
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(c.e, vec3(p.x - f.x * 0.40f, p.y - f.y * 0.40f, p.z - 0.24f), FALSE, FALSE, FALSE, -1.0f), ENTITY::SET_ENTITY_ROTATION(c.e, t, 2, FALSE);
                logf("furniture: it is fixed: sunk down instead");
            }
        }
        c = Chair{};
        if (may && r.catchState == 0 && !g_cfg.catchGround.empty() && on(GROUND) && ourScenario(me, Hash(g_cfg.catchGround[0]), -1, TRUE, 0, -1.0f, FALSE)) {
            r.catchHash = g_cfg.catchGround[0], r.catchLow = true, r.leisure = true, r.atWall = false, r.turnAt = -1, r.wayTold = false, cfit::g_popMost.store(0.f);
            r.catchState = 2, r.catchSince = g_now, r.catchKnown = false, r.catchGone = -1, r.catchDone = -1;
            logf("furniture: on the ground now");
        }
        return;
    }
    const float by = std::min(3.f, g_furnBy / 100.f);
    if (g_move.stood && c.looked && may && part >= 0.15f && g_furnBy > 0 && !quietSeat()) {  // (0.73.52) getting up
        const char* what = c.kind == 3 ? "bench" : c.kind ? "chair" : "seat";
        if (c.gives > 0 && c.lined) {  // it groaned, and they got up in time
            g_chairCalm = std::max(g_chairCalm, g_now + 120.0);
            logf("furniture: up in time, %.1f s before it would have given way: the %s holds", c.gives - g_now, what);
            if (on(NOTICES)) newsf(news::TOAST, "Living Large: up in time: the %s holds", what);
        }
        const bool creak = rnd01() < std::min(1.f, (0.25f + 0.5f * part) * by);
        if ((c.kind == 1 || c.kind == 2) && alive(c.e)) {  // a chair or a stool: pushed back a little as they stand (a bench is too heavy)
            const Vector3 p = ENTITY::GET_ENTITY_COORDS(c.e, FALSE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
            const float k = (0.5f + 0.8f * part) * std::min(1.5f, by) * (c.kind == 1 ? 1.f : 0.7f);
            ENTITY::APPLY_FORCE_TO_ENTITY(c.e, 1, vec3(-f.x * k, -f.y * k, 0.f), vec3(0.f, 0.f, 0.f), 0, FALSE, TRUE, TRUE, FALSE, TRUE);
            g_scoot.e = c.e, g_scoot.at = g_now, g_scoot.was[0] = p.x, g_scoot.was[1] = p.y, g_scoot.creak = creak;
        } else if (creak) hear(CREAK), acted("Furniture Complains");
    }
    if (!may || !g_move.seated || r.catchState != 0 || part < 0.15f || (g_furnBy <= 0 && !asked)) {
        if (asked) notifyf("Living Large: sit down first (a bench, a chair)"), g_chairAsk = -1;
        c = Chair{};
        return;
    }
    if (c.since < 0) c.since = g_now, c.creak = -1;
    if (g_move.sat && !asked && !quietSeat() && rnd01() < std::min(1.f, (0.4f + 0.6f * part) * by)) {  // (0.73.52) dropping onto it
        hear(CREAK), shake(0, 0.2f, -1.f, 0.22f + 0.30f * part), acted("Furniture Complains");
        if (rnd01() < 0.3f * part) snicker(me, here, Ped{}, 0.6f, 1.2);
    }
    if (!c.looked && g_now - c.since > 0.8) {
        c.looked = true;
        if (under(me, here, &c.e)) c.key = modelOf(c.e), c.kind = seatKind(c.key);
        static int told = 0;
        if (told++ < 30) logf("furniture: they sit on model %016llX, %s%s", static_cast<unsigned long long>(c.key), c.kind == 1 ? "a flimsy chair or stool" : c.kind == 2 ? "a chair" : c.kind == 3 ? "a bench" : c.key ? "not a chair, stool or bench" : "part of the map", g_homeHere ? ", at home: never breaks" : g_indoors && g_homes.empty() ? ", indoors and no home known yet: doesn't break" : "");
        if (mayBreak(c.kind) && g_now >= g_chairCalm && rnd01() < (0.08f + 0.32f * part) * by * (c.kind == 1 ? 1.f : c.kind == 2 ? 0.5f : 0.3f)) c.gives = g_now + 9.0 + 9.0 * rnd01(), c.creak = c.gives - kChairWarn;  // (0.73.52: was 5-14 s, groaning the last 3.2)
    }
    if (asked && g_homeHere) { g_chairAsk = -1; notifyf("Living Large: they are at home: seats never break here"); return; }
    if (asked && !c.looked) return;  // (which seat it is comes first)
    if (quietSeat() && !asked && c.warned == 0) { c.gives = -1, c.creak = -1; return; }  // no creak, nobody laughs, nothing breaks
    if (asked) g_chairAsk = -1, c.gives = g_now + 3.5, c.creak = g_now + 0.2, c.warned = 1;  // (0.73.52: 3.5 s, was 2.4: the groan and the line first)
    if (c.creak > 0 && g_now >= c.creak) {  // (0.73.52) only before it gives way: a groan, then groans and creaks in turn
        if (c.gives > 0) {
            hear(!c.lined || c.warned % 2 == 0 ? GROAN : CREAK), shake(0, 0.2f, -1.f, 0.30f + 0.25f * part), acted("Furniture Complains");
            if (!c.lined) {
                c.lined = true;
                const char* what = c.kind == 3 ? "bench" : "chair";
                logf("furniture: the %s groans: %.1f s to get up before it gives way", what, c.gives - g_now);
                if (on(NOTICES)) newsf(news::TOAST, "Living Large: the %s groans: get up before it gives way", what);
            }
            ++c.warned, c.creak = g_now + 1.5;
        } else c.creak = -1;
    }
    if (c.gives > 0 && g_now >= c.gives) {
        hear(CRACK), shake(0, -0.2f, -1.f, 2.2f + 1.2f * part);
        if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 350, 230);
        if (on(CAMERA)) CAM::SHAKE_GAMEPLAY_CAM(shakeId(), 0.14f);
        if (c.kind && alive(c.e)) { const Vector3 p = ENTITY::GET_ENTITY_COORDS(c.e, FALSE); c.was[0] = p.x, c.was[1] = p.y, c.was[2] = p.z; }
        if (c.kind && alive(c.e) && c.kind != 3) {  // kicked out from under them
            const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
            ENTITY::FREEZE_ENTITY_POSITION(c.e, FALSE), ENTITY::SET_ENTITY_HAS_GRAVITY(c.e, TRUE), PHYSICS::ACTIVATE_PHYSICS(c.e);
            ENTITY::APPLY_FORCE_TO_ENTITY(c.e, 1, vec3(-f.x * 2.6f, -f.y * 2.6f, 1.2f), vec3(0.f, 0.f, 0.3f), 0, FALSE, TRUE, TRUE, FALSE, TRUE);
        }
        ourClearTasks(me, FALSE, FALSE);
        Mood::add(g_kept[moodWho(who)], -4.f * Mood::hurtBy(g_kept[moodWho(who)], g_now), SRC_LOOKS), snicker(me, here, Ped{}, 0.95f, 0.8);
        tips::due(tips::SEAT);  // (0.73.5)
        if (on(NOTICES)) newsf(news::TOAST, "Living Large: the %s gave way", c.kind == 3 ? "bench" : "chair");
        logf("furniture: it gives way after %.0f s", g_now - c.since), acted("Seats That Break");
        g_chairCalm = g_now + 240.0, c.sitOn = g_now + 0.15;
    }
}

// ---- crowds: whoever is in the way is pushed aside, and says so
const char* const kPushed[] = {"Hey!", "Whoa!", "Watch it!", "Excuse you!", "Oof.", "Easy there!", "Okay, okay!", "Sorry!", "I'm moving!", "Dude!"};
void crowdTick(const Ped& me, float dt, const Vector3& here, bool may, float speed, float part) {
    static std::vector<std::pair<Entity, double>> had;
    static double next = 0, slow = -10;
    g_crowdRate += ((g_now - slow < 0.7 ? 1.f - std::min(0.28f, 0.16f * g_crowdBy / 100.f) : 1.f) - g_crowdRate) * (1.f - std::exp(-dt / 0.18f));
    if (!may || g_crowdBy <= 0 || part < 0.15f || speed < 0.5f || speed > 5.f || g_now < next) return;
    next = g_now + 0.1;
    had.erase(std::remove_if(had.begin(), had.end(), [](const std::pair<Entity, double>& k) { return g_now - k.second > 5.0; }), had.end());
    const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
    // (0.73.90) Only who really touches her: centre to centre, her front (about 0.2 m, 0.45 m at Max) and theirs (about 0.25 m), a
    // little ahead for her speed. It reached 0.62 + 0.34 * part + 0.1 * speed (up to 1.45 m), so people were pushed from well
    // away (F031, 2026-12-27: "pushed aside without even touching them").
    const float reach = 0.48f + 0.25f * part + 0.04f * speed, wide = 0.28f + 0.22f * part, by = std::min(2.f, g_crowdBy / 100.f);
    forNearby(me, [&](const Ped& e) {
        const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
        const float dx = q.x - here.x, dy = q.y - here.y, ahead = dx * f.x + dy * f.y, right = dx * f.y - dy * f.x;
        if (ahead < 0.15f || ahead > reach || std::fabs(right) > wide || std::fabs(q.z - here.z) > 0.8f) return false;
        for (auto& k : had) if (k.first == e) return false;
        if (!stranger(e, me)) return false;
        had.push_back({e, g_now});
        const float s = right >= 0 ? 1.f : -1.f, x = f.y * s, y = -f.x * s;
        float p[3], n[3];
        const bool stands = idles(e);
        if (stands && !ray(vec3(q.x, q.y, q.z), vec3(q.x + x * 1.2f, q.y + y * 1.2f, q.z), e, p, n))  // a quick step to their side, where there is room
            TASK::TASK_GO_STRAIGHT_TO_COORD(e, q.x + x * 0.8f + f.x * 0.2f, q.y + y * 0.8f + f.y * 0.2f, q.z, 1.6f, Any(1600), 0, Any(0), 0.2f, 0.f, 0);
        else {
            // (0.73.90) a nudge, a change of their speed: it was up to 4.6 m/s, which threw people to the ground (F031). Now at most
            // about a walking step's worth, 1.4 m/s at Max with the row at 200 %: they are moved aside on their feet.
            const float push = std::min(1.4f, (0.45f + 0.35f * part) * by);
            ENTITY::APPLY_FORCE_TO_ENTITY(e, 1, vec3((x * 0.85f + f.x * 0.4f) * push, (y * 0.85f + f.y * 0.4f) * push, 0.f), Vector3{}, 0, FALSE, TRUE, TRUE, FALSE, TRUE);
        }
        shake(-x * 0.5f - f.x * 0.6f, -y * 0.5f - f.y * 0.6f, 0.1f, (0.35f + 0.16f * speed) * (0.5f + 0.5f * part) * by);
        slow = g_now;
        if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 60, 70);
        static int last = -1;
        if (g_jokes + g_kind > 0 && !g_line[0].text && rnd01() < 0.7f) {
            int i = int(rnd01() * 0.999f * float(std::size(kPushed)));
            if (i == last) i = (i + 1) % int(std::size(kPushed));
            last = i, sayOver(0, e, kPushed[i], 0xFFE0B0, 0.05, 1.6);
        }
        static int told = 0;
        acted("Pushing Through Crowds");
        if (told++ < 30) logf("crowd: one %s at %.2f m ahead, %.2f beside, pushed at %.1f m/s", stands ? "standing" : "walking", ahead, right, speed);
        return true;  // (one at a time)
    });
}

// ---- sticky seats: in the heat the skin stays on the seat a moment longer
struct Stick { double since = -1, peelAt = -100, left = -100; bool on = false; float hold = 0; } g_sticky;
void stickTick(float dt, bool hot, bool foot, bool special, float part) {
    Stick& k = g_sticky;
    const float sit = g_crouched ? 0.f : cfit::g_sitNow.load(std::memory_order_relaxed);
    float to = 0;
    if (g_stickBy <= 0 || special || part <= 0) k.on = false, k.since = -1;
    else if (sit > 0.6f) {
        if (k.since < 0) k.since = g_now;
        if (hot && g_now - k.since > (g_soakNow > 60.f ? 6.0 : 12.0)) k.on = true;  // (0.73.1: sooner, soonest soaked through; was 20 s)
        if (k.on && sit < 0.92f) to = Mood::to01((0.92f - sit) / 0.30f);
    } else {
        k.since = -1;
        if (k.on && sit > 0.38f) to = 1.f;
        else if (k.on) {  // it lets go
            k.on = false, k.peelAt = g_now;
            if (!quietSeat()) hear(PEEL);
            shake(0, 0, 1.f, (1.0f + 1.0f * part) * std::min(2.f, g_stickBy / 100.f));
            if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 140, 150);
            static double toldAt = -1e9;  // (0.73.1: every time, at most every 2 minutes; was a 35 % chance)
            if (on(NOTICES) && g_now - toldAt > 120.0) toldAt = g_now, newsf(news::TOAST, "Living Large: %s", g_soakNow > 60.f ? "sweaty clothes peel off the seat with a sound" : "sweaty skin peels off the seat. Ew");
            logf("sticky: off the seat%s", foot ? "" : " of the car"), acted("Sticky Seats");
        }
    }
    k.hold += (to - k.hold) * (1.f - std::exp(-dt / (to > k.hold ? 0.16f : 0.05f)));
    cfit::g_stick.store(k.hold < 0.004f ? 0.f : std::min(2.f, 1.6f * k.hold * (0.4f + 0.6f * part) * std::min(2.f, g_stickBy / 100.f)), std::memory_order_relaxed);  // (0.73.1: 1.6 times as far)
}
void worldOver() {
    g_water = Water{}, g_quake = Quake{}, g_chair = Chair{}, g_sticky = Stick{}, g_quakeTilt = 0, g_crowdRate = 1;
    cfit::g_float.store(0.f), cfit::g_stick.store(0.f);
}
