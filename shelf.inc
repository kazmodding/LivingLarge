// Living Large: the belly as a shelf (0.48.0), inside namespace fx, after body.inc. A drink, a snack or the phone put on the belly while they sit. The place comes from the
// live surface (press.inc, Press::shelf), the arm from gesture.inc (GRAB). Made by Kerosene's own spawn call in a job, and attached to the body, so that it goes along in a car.
//   ask      a hand goes to the belly, the thing is made meanwhile, out of sight below
//   on       it stands there and goes with every breath; now and then the hand takes it to the mouth (a snack: only the hand goes), and after some sips it is empty
//   off      put away under the hand; or it falls: they get up with it still there, a hard knock, a crash
#include "hold.inc"
int g_shelfLean = 12;  // (0.52.0) degrees they have to lean back for it
bool g_leanShown = false;
float leansBack() { return cfit::g_backLean.load(std::memory_order_relaxed) * 57.29578f; }
int g_shelf = 100, g_shelfWhat = 0;  // percent: how often; 0 anything, 1 a drink, 2 a snack, 3 the phone
struct Thing { const char* model; int kind; };  // 1 drink, 2 snack, 3 phone
const Thing kThings[] = {{"prop_am_soda_ecola_can_01a_open", 1}, {"prop_am_cup_paper_sprunk_01a", 1}, {"prop_am_drink_soda_pw_01a", 1}, {"prop_am_energy_blackdragon_can_01b", 1}, {"prop_am_cup_paper_01a", 1},
                         {"prop_am_snack_chips_quads_bag_01a_open", 2}, {"prop_am_snack_candy_bar_meteorite_01a", 2}, {"prop_am_smartphone_01a", 3}, {"prop_am_smartphone_04a", 3}};
struct ShelfJob { std::atomic<int> state{0}; std::atomic<bool> drop{false}; uint64_t out[2] = {}, key = 0; float at[4] = {}; } g_shelfJob;  // 0 nothing, 1 being made, 2 made, 3 refused; drop (0.73.25): put away while being made
// (0.73.25) What stayed in the game. Insert frees the mod with the thing still on the body (Kerosene's API is let go first, and its spawn list
// is each copy's own: delete_spawned can't reach what an earlier copy made), and one put away while it was being made was never deleted (it
// also kept every later one from coming). Now: just before a reload ViceHook's unload handler deletes it with the game's own calls; while
// it is out it is tagged as ours (entityOwnerSet) and written in left_on.ini; and each start looks twice for leftovers (shelfLeftovers).
constexpr const char* kShelfTag = "Living Large: belly shelf";
bool g_shelfUnloading = false;  // the unload handler ran: nothing more is made
struct ShelfVh {  // ViceHook's, looked up (the menu test's ViceHook doesn't have them)
    BOOL (*tag)(Entity, const char*) = nullptr;
    int (*tagged)(const char*, Entity*, int) = nullptr;
    int (*owner)(Entity, char*, int) = nullptr;
    int (*all)(int, Entity*, int) = nullptr;
    void (*line)(const char*) = nullptr;  // ViceHook.log straight, for the unload handler
};
const ShelfVh& shelfVh() {
    static ShelfVh v;
    static bool tried = false;
    if (!tried) {
        tried = true;
        if (const HMODULE m = GetModuleHandleW(L"ViceHook.dll")) {
            v.tag = reinterpret_cast<decltype(v.tag)>(reinterpret_cast<void*>(GetProcAddress(m, "entityOwnerSet")));
            v.tagged = reinterpret_cast<decltype(v.tagged)>(reinterpret_cast<void*>(GetProcAddress(m, "entitiesOwnedBy")));
            v.owner = reinterpret_cast<decltype(v.owner)>(reinterpret_cast<void*>(GetProcAddress(m, "entityOwnerGet")));
            v.all = reinterpret_cast<decltype(v.all)>(reinterpret_cast<void*>(GetProcAddress(m, "worldGetAll")));
            v.line = reinterpret_cast<decltype(v.line)>(reinterpret_cast<void*>(GetProcAddress(m, "logLine")));
        }
    }
    return v;
}
uint64_t g_thingKey[std::size(kThings)] = {};  // the models' keys, from Kerosene once
int thingOf(const Entity& e, bool ask = true) {  // ask: Kerosene may be asked for the keys
    if (!g_thingKey[0] && ask && g_api) for (size_t i = 0; i < std::size(kThings); ++i) g_thingKey[i] = g_api->model_key(C(), kThings[i].model);
    const uint64_t m = modelOf(e);
    for (int i = 0; m && i < int(std::size(kThings)); ++i) if (g_thingKey[i] == m) return i;
    return -1;
}
// Deleted the way Kerosene's own delete does it (made a mission entity of ours, DELETE_ENTITY by address), else DELETE_OBJECT; one that
// still stands is hidden. The game's calls, not Kerosene's API: they reach what an earlier copy made too. True: it is gone.
// quiet: Kerosene isn't used at all (the unload handler): its line goes to ViceHook.log straight.
bool shelfRemove(const Entity& e, const char* why, bool quiet = false) {
    if (!alive(e)) return true;
    const int i = thingOf(e, !quiet);
    if (shelfVh().tag) shelfVh().tag(e, nullptr);
    ENTITY::DETACH_ENTITY(e, FALSE, FALSE);
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(e, TRUE, TRUE);
    alignas(16) Entity ref = e;
    ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&ref));
    if (ENTITY::DOES_ENTITY_EXIST(e)) ref = e, OBJECT::DELETE_OBJECT(reinterpret_cast<Any>(&ref));
    const bool gone = !ENTITY::DOES_ENTITY_EXIST(e);
    if (!gone) ENTITY::SET_ENTITY_VISIBLE(e, FALSE), ENTITY::SET_ENTITY_COLLISION(e, FALSE, FALSE, FALSE), ENTITY::FREEZE_ENTITY_POSITION(e, TRUE);
    char b[200];
    snprintf(b, sizeof b, "shelf: %s: %s %s", why, i >= 0 ? kThings[i].model : "(its model not known now)", gone ? "deleted" : "would not be deleted: hidden");
    if (!quiet) logf("%s", b);
    else if (shelfVh().line) {
        char l[230];
        snprintf(l, sizeof l, "[Living Large] %s", b), shelfVh().line(l);
    }
    return gone;
}
struct Shelf {
    enum { NO, ASK, ON, FELL } st = NO;
    int what = 0, sips = 0, tries = 0, again = 0;
    double from = 0, next = -1, sipAt = -1, calm = -1, gone = -1;
    uint64_t h[2] = {};
    float mn[3] = {}, mx[3] = {}, put[3] = {9.f, 9.f, 9.f}, tip = 9.f, lastV = 0;
    Hold hold;
    bool loose = false, taken = false, wanted = false, held = false;  // (held: too steep to stand by itself, the hand stays on it)  // (loose: not attached, put there every update)
    Entity e() const { Entity x; x.a = h[0], x.b = h[1]; return x; }
} g_shelved;
bool g_shelfBad = false;      // it didn't go where it was put: not again until the next start
double g_shelfNow = -1;       // Try It
void KEROSENE_CALL shelfJob(void*) {
    ShelfJob& j = g_shelfJob;
    uint64_t out[2] = {};
    const int32_t rc = g_api->spawn_object(C(), j.key, j.at[0], j.at[1], j.at[2], 0.f, out);
    j.out[0] = out[0], j.out[1] = out[1];
    if (rc != KEROSENE_OK) logf("shelf: not made (%d)", rc);
    if (j.drop.exchange(false)) {  // (0.73.25) put away meanwhile: gone at once
        const int32_t d = rc == KEROSENE_OK && g_api ? g_api->delete_spawned(C(), out) : KEROSENE_OK;
        logf("shelf: made after it was put away: %s", rc != KEROSENE_OK ? "not made anyway" : d == KEROSENE_OK ? "deleted at once" : "could not be deleted");
        j.state.store(0);
        return;
    }
    j.state.store(rc == KEROSENE_OK ? 2 : 3);
}
void shelfAway() {  // at once
    Shelf& s = g_shelved;
    // (0.50.6) unloading by Insert, Kerosene's API is let go first: the thing stays where it is. Until 0.50.5 this faulted, the rest of the
    // clean-up was skipped, and the game crashed a minute later in the unloaded plugin
    if (g_shelfJob.state.load() == 1) g_shelfJob.drop.store(true), logf("shelf: put away while it is being made: it goes as soon as it is");  // (0.73.25)
    if (g_shelfJob.state.load() == 2 && g_api) g_api->delete_spawned(C(), g_shelfJob.out);
    if (g_shelfJob.state.load() == 2) g_shelfJob.state.store(0);
    if ((s.h[0] || s.h[1]) && g_api) g_api->delete_spawned(C(), s.h), leftOnShelf(nullptr);  // (0.73.25: without the API the note stays, for the next start)
    s = Shelf{}, s.next = g_now + 60.0;
    cfit::g_shelfR.store(0.f), cfit::g_sip.store(0.f);
}
void shelfFalls(const Ped& me, const char* why) {
    Shelf& s = g_shelved;
    if (!alive(s.e())) return shelfAway();
    const Entity e = s.e();
    ENTITY::DETACH_ENTITY(e, TRUE, TRUE);
    ENTITY::FREEZE_ENTITY_POSITION(e, FALSE), ENTITY::SET_ENTITY_HAS_GRAVITY(e, TRUE), ENTITY::SET_ENTITY_COLLISION(e, TRUE, TRUE, FALSE), PHYSICS::ACTIVATE_PHYSICS(e);
    const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
    ENTITY::SET_ENTITY_VELOCITY(e, vec3(f.x * 0.7f, f.y * 0.7f, 0.5f));
    s.st = Shelf::FELL, s.gone = g_now + 20.0, cfit::g_shelfR.store(0.f), cfit::g_sip.store(0.f);
    logf("shelf: it falls: %s", why);
}
// The body's own axes in the world, and a place in the world as the body sees it (right, ahead, up of its middle).
struct Axes { float o[3], x[3], y[3], z[3]; };
Axes axesOf(const Ped& me) {
    const Vector3 c = ENTITY::GET_ENTITY_COORDS(me, FALSE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
    const float h = std::sqrt(std::max(0.01f, f.x * f.x + f.y * f.y));
    Axes a{{c.x, c.y, c.z}, {f.y / h, -f.x / h, 0.f}, {f.x, f.y, f.z}, {}};
    a.z[0] = a.x[1] * a.y[2] - a.x[2] * a.y[1], a.z[1] = a.x[2] * a.y[0] - a.x[0] * a.y[2], a.z[2] = a.x[0] * a.y[1] - a.x[1] * a.y[0];
    return a;
}
void seenAt(const Axes& a, const Entity& e, float* o) {
    const Vector3 w = ENTITY::GET_ENTITY_COORDS(e, FALSE);
    const float d[3] = {w.x - a.o[0], w.y - a.o[1], w.z - a.o[2]};
    o[0] = d[0] * a.x[0] + d[1] * a.x[1] + d[2] * a.x[2], o[1] = d[0] * a.y[0] + d[1] * a.y[1] + d[2] * a.y[2], o[2] = d[0] * a.z[0] + d[1] * a.z[1] + d[2] * a.z[2];
}
void attachAt(const Entity& e, const Ped& me, const float* o, const float* turn) {
    ENTITY::ATTACH_ENTITY_TO_ENTITY(e, me, 0, vec3(o[0], o[1], o[2]), vec3(turn[0], turn[1], turn[2]), FALSE, FALSE, FALSE, FALSE, 2);
}
void loosen(const char* why) {
    Shelf& s = g_shelved;
    s.loose = true, s.hold.bad = s.hold.age = 0;
    for (float& f : s.hold.fix) f = 0;
    ENTITY::DETACH_ENTITY(s.e(), FALSE, FALSE), ENTITY::SET_ENTITY_COLLISION(s.e(), FALSE, FALSE, FALSE), ENTITY::FREEZE_ENTITY_POSITION(s.e(), TRUE);
    logf("shelf: %s: put there every update instead", why);
}
// The tries out of sight (hold.inc), while the hand is on its way. True: known, or done without.
bool shelfKnown(const Ped& me) {
    Shelf& s = g_shelved;
    if (s.loose || s.hold.st == Hold::OK) return true;
    if (s.hold.st == Hold::PROBE) {
        float seen[3], o[3];
        const float none[3] = {};
        if (s.hold.i == 0 && s.hold.wait == 0) ENTITY::FREEZE_ENTITY_POSITION(s.e(), FALSE);
        seenAt(axesOf(me), s.e(), seen);
        if (s.hold.probe(seen, o)) attachAt(s.e(), me, o, none);
        if (s.hold.st == Hold::PROBE) return false;
        const Hold& h = s.hold;
        logf("shelf: the game's place to attach to is %.2f %.2f %.2f from the body's middle; its axes: %.2f %.2f %.2f, %.2f %.2f %.2f, %.2f %.2f %.2f", h.t[0], h.t[1], h.t[2], h.R[0][0], h.R[1][0], h.R[2][0], h.R[0][1], h.R[1][1],
             h.R[2][1], h.R[0][2], h.R[1][2], h.R[2][2]);
    }
    if (s.hold.st == Hold::FAIL) {  // (they moved meanwhile)
        if (++s.again < 4) { s.hold = Hold{}; return false; }
        loosen("the tries made no sense");
    }
    return true;
}
// Where it is now, in the body's own space. still: nothing carries the body along (its place and the thing's are told a frame apart).
void shelfPut(const Ped& me, const float* c, float tip, bool still) {
    Shelf& s = g_shelved;
    const Entity e = s.e();
    const bool flat = s.what == 3 && s.mx[1] - s.mn[1] < s.mx[2] - s.mn[2];  // (a phone modelled upright: laid down)
    const float a = tip + (flat ? 1.5708f : 0.f), cs = std::cos(a), sn = std::sin(a), my = 0.5f * (s.mn[1] + s.mx[1]), mz = 0.5f * (s.mn[2] + s.mx[2]);
    const float p[3] = {c[0] - 0.5f * (s.mn[0] + s.mx[0]), c[1] - (my * cs - mz * sn), c[2] - (my * sn + mz * cs)};
    const Axes x = axesOf(me);
    float seen[3];
    seenAt(x, e, seen);
    const bool fine = s.hold.check(p, seen, still);
    if (++s.tries == 30 || s.tries == 300) logf("shelf: put at %.2f %.2f %.2f, %.3f m off after %d updates", p[0], p[1], p[2], s.hold.err, s.tries);
    if (!fine) {
        if (!s.loose) loosen("it doesn't stay where it is attached");
        else { g_shelfBad = true, logf("shelf: it won't stay there either (%.2f m off): off until asked for again", s.hold.err); return shelfAway(); }
    }
    if (s.loose) {
        const float q[3] = {p[0] + s.hold.fix[0], p[1] + s.hold.fix[1], p[2] + s.hold.fix[2]};
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(e, vec3(x.o[0] + x.x[0] * q[0] + x.y[0] * q[1] + x.z[0] * q[2], x.o[1] + x.x[1] * q[0] + x.y[1] * q[1] + x.z[1] * q[2], x.o[2] + x.x[2] * q[0] + x.y[2] * q[1] + x.z[2] * q[2]), FALSE, FALSE, FALSE, -1.0f);
        return;
    }
    float o[3], turn[3];
    s.hold.offset(p, o), s.hold.turn(a, turn);
    if (std::fabs(o[0] - s.put[0]) + std::fabs(o[1] - s.put[1]) + std::fabs(o[2] - s.put[2]) < 0.0007f && std::fabs(a - s.tip) < 0.004f) return;
    memcpy(s.put, o, 12), s.tip = a;
    attachAt(e, me, o, turn);
}
// Something in their hands. (On a seat the idle itself may count as one, "Item Sit Chair": only eating does then)
bool handsBusy(const Ped& me) { return TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) && (!cfit::g_seatPose.load(std::memory_order_relaxed) || eating(me)); }
// (0.73.25) At start, and once more 5 s later: what an earlier copy left. Tagged as ours; the one left_on.ini names (the same game only);
// and any of kThings' models attached to the character, or loose within 3 m of them without collision (as ours are). Only ever these
// models, never this copy's own, never one another mod tagged as theirs, and not in a scene or while the hands hold something or the phone is
// out (the game's own phone or snack in the hand). (Review: loose ones also only frozen, as ours are; the wait is handsBusy, not any item
// task, which is on in every seat; the second check 5 s after the first one that ran.)
void shelfLeftovers(const Ped& me) {
    static int runs = 0;
    static double first = -1;  // when the first check ran
    if (runs >= 2 || !alive(me) || !g_api) return;
    if (runs == 1 && g_now - first < 5.0) return;
    if (g_scene || PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) || handsBusy(me)) return;  // (later)
    if (++runs == 1) first = g_now;
    leftOnRead();
    Entity job;
    job.a = g_shelfJob.state.load() == 2 ? g_shelfJob.out[0] : 0, job.b = g_shelfJob.state.load() == 2 ? g_shelfJob.out[1] : 0;
    const Entity mine = g_shelved.e();
    auto ours = [&](const Entity& e) { return (mine.valid() && e == mine) || (job.valid() && e == job); };
    int found = 0, gone = 0;
    auto drop = [&](const Entity& e, const char* why) { ++found, gone += shelfRemove(e, why) ? 1 : 0; };
    if (shelfVh().tagged) {
        Entity l[16];
        const int n = std::min(16, shelfVh().tagged(kShelfTag, l, 16));
        for (int i = 0; i < n; ++i) if (alive(l[i]) && !ours(l[i]) && thingOf(l[i]) >= 0) drop(l[i], "start: an earlier copy's (tagged)");
    }
    if (runs == 1 && g_shelfLeftWas[2] == GetCurrentProcessId()) {
        Entity e;
        e.a = g_shelfLeftWas[0], e.b = g_shelfLeftWas[1];
        if (alive(e) && !ours(e) && thingOf(e) >= 0) drop(e, "start: an earlier copy's (left_on.ini)");
    }
    int seen = -1;
    if (shelfVh().all) {
        static Entity all[4096];
        seen = std::min(int(std::size(all)), shelfVh().all(VH_WORLD_OBJECTS, all, int(std::size(all))));
        const Vector3 c = ENTITY::GET_ENTITY_COORDS(me, FALSE);
        auto theirs = [&](const Entity& e) {  // tagged by someone else (ours, or no tag: may be ours)
            char o[72] = "";
            return shelfVh().owner && shelfVh().owner(e, o, int(sizeof o)) > 0 && strcmp(o, kShelfTag) != 0;
        };
        for (int i = 0; i < seen; ++i) {
            const Entity& e = all[i];
            if (ours(e) || !alive(e) || thingOf(e) < 0 || theirs(e)) continue;
            const bool on = ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(e, me) != FALSE;
            bool loose = false;
            if (!on) {
                const Vector3 p = ENTITY::GET_ENTITY_COORDS(e, FALSE);
                const float dx = p.x - c.x, dy = p.y - c.y, dz = p.z - c.z;
                loose = dx * dx + dy * dy + dz * dz < 9.f && ENTITY::IS_ENTITY_ATTACHED(e) == FALSE && ENTITY::GET_ENTITY_COLLISION_DISABLED(e) != FALSE && ENTITY::_IS_ENTITY_FROZEN(e) != FALSE;
            }
            if (on || loose) drop(e, on ? "start: one of its things on the body" : "start: one of its things loose by them, frozen, without collision");
        }
    }
    if (g_shelfLeftWas[0] || g_shelfLeftWas[1]) g_shelfLeftWas[0] = g_shelfLeftWas[1] = g_shelfLeftWas[2] = 0;
    logf("shelf: start check %d: %d left over found, %d deleted (%s)", runs, found, gone, seen < 0 ? "the world's objects can't be listed in this ViceHook" : "objects looked at");
}
// (0.73.25) ViceHook's unload handler (registered in DllMain): on the script thread just before a reload frees the mod; natives work, nothing
// may wait. Kerosene's API is not used here (it may be going too). Must be safe to call twice.
void shelfUnload() {
    g_shelfUnloading = true;
    Shelf& s = g_shelved;
    bool all = true;
    if (s.h[0] || s.h[1]) all = shelfRemove(s.e(), "unloading: put away", true) && all;
    if (g_shelfJob.state.load() == 2) {
        Entity e;
        e.a = g_shelfJob.out[0], e.b = g_shelfJob.out[1];
        all = shelfRemove(e, "unloading: just made, put away", true) && all;
        g_shelfJob.state.store(0);
    } else if (g_shelfJob.state.load() == 1) g_shelfJob.drop.store(true);
    const bool had = s.h[0] || s.h[1] || s.st != Shelf::NO;
    s = Shelf{};
    cfit::g_shelfR.store(0.f), cfit::g_sip.store(0.f);
    if (had && all) leftOnShelf(nullptr);
}
// Asked for, and nothing comes: why. nullptr: no reason known
const char* shelfNo(const Ped& me, int stage, bool sits, bool quiet, float speed, bool fits) {
    if (partOf(stage) <= 0) return "their belly is too small for it (from Chubby 1 on)";
    if (!KEROSENE_API_HAS(g_api, spawn_object)) return "this needs Kerosene 0.12 or later";
    if (!sits) return "sit down first, with empty hands: a bench, a chair, or in a car (not a bike)";
    if (!quiet) return "not while fighting, aiming, wanted or catching breath";
    if (speed >= 0.5f) return "not while the car moves: stop first";
    if (WEAPON::IS_PED_ARMED(me, 7)) return "put the weapon away first";
    if (PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE)) return "put the phone away first";
    if (handsBusy(me)) return "their hands aren't empty";
    if (leansBack() < float(g_shelfLean)) return "they sit too upright: they have to lean back for it";
    if (fits) return nullptr;
    switch (cfit::g_shelfNo.load(std::memory_order_relaxed)) {
        case 1: return "the body's surface isn't known yet: try again in a few seconds";
        case 2: return "they lean too far over or back in this seat";
        case 4: return "there is no belly that shows in this pose";
        default: return "they don't sit properly yet: try again in a moment";
    }
}
// sits: on a seat, on foot or in a vehicle; quiet: no fight, nobody after them, no scene; speed: the body's, a vehicle's too. After gestureTick: the hand is this one's when needed.
void shelfTick(const Ped& me, int stage, float dt, const Vector3& here, bool sits, bool quiet, bool wheel, float speed) {
    Shelf& s = g_shelved;
    const bool still = speed < 0.5f;
    (void)dt;
    if (g_leanShown) {  // for finding the right angle
        char b[120];
        snprintf(b, sizeof b, "Leaning back %.0f deg (shelf from %d)%s", leansBack(), g_shelfLean, !sits ? ", not seated" : leansBack() >= float(g_shelfLean) ? ", enough" : ", too upright");
        drawText(b, 0.501f, 0.0615f, 0.026f, 0x000000CCu, 1), drawText(b, 0.5f, 0.06f, 0.026f, sits && leansBack() >= float(g_shelfLean) ? 0x9BE59BF2u : 0xFFFFFFF2u, 1);
    }
    {   // for the log: each seat once they have settled in it
        static double satAt = -1;
        static int told = 0;
        if (!sits) satAt = -1; else if (satAt < 0) satAt = g_now;
        if (satAt > 0 && g_now - satAt > 6.0) { satAt = 1e18; if (told++ < 40) logf("shelf: in this seat they lean back %.0f deg (needed: %d)", leansBack(), g_shelfLean); }
    }
    static double upright = -1;  // since when they have sat too upright for it
    if (leansBack() >= float(g_shelfLean) - (s.st == Shelf::NO ? 0.f : 4.f)) upright = -1; else if (upright < 0) upright = g_now;
    if (s.st == Shelf::FELL) { if (g_now > s.gone) shelfAway(); return; }
    if (g_shelf <= 0 && s.st == Shelf::NO && g_shelfNow < 0) return;
    const float hit = std::fabs(speed - s.lastV);
    static double vAt = 0;
    bool crash = false;
    if (g_now - vAt > 0.2) crash = hit > 4.5f && g_now - vAt < 0.5, s.lastV = speed, vAt = g_now;
    const bool asked = g_shelfNow > 0 && g_now - g_shelfNow < 8.0;
    if (!asked) g_shelfNow = -1;
    if (!sits) s.calm = -1; else if (s.calm < 0) s.calm = g_now;
    const bool fits = cfit::clockNow() - double(cfit::g_shelfSeen.load(std::memory_order_relaxed)) * 1e-6 < 0.4;
    if (s.st == Shelf::NO) {
        // looked for only while they sit and it could come
        if (asked && g_shelfBad) g_shelfBad = false, logf("shelf: asked for: tried once more");
        if (asked && g_now - g_shelfNow > 1.5) {
            if (const char* why = shelfNo(me, stage, sits, quiet, speed, fits)) { notifyf("Living Large: %s", why), logf("shelf: asked for, but: %s", why), g_shelfNow = -1; return; }
        }
        const bool may = !g_shelfBad && !g_shelfUnloading && upright < 0 && sits && quiet && partOf(stage) > 0 && KEROSENE_API_HAS(g_api, spawn_object) && still;
        if (s.next < 0) s.next = g_now + 20.0;
        const bool due = may && (asked || (g_shelf > 0 && g_now - s.calm > 10.0 && g_now >= s.next));
        cfit::g_shelfR.store(due ? 0.034f : 0.f, std::memory_order_relaxed);
        if (!due || !fits || g_shelfJob.state.load() != 0) return;
        static double look = 0;
        if (g_now < look) return;
        look = g_now + 0.5;
        if (WEAPON::IS_PED_ARMED(me, 7) || PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) || handsBusy(me)) return;
        // which: never the same twice, and only what this game has
        static int last = -1;
        int pick[std::size(kThings)], n = 0;
        for (int i = 0; i < int(std::size(kThings)); ++i) if ((g_shelfWhat == 0 || g_shelfWhat == kThings[i].kind) && i != last && g_api->model_kind(C(), g_api->model_key(C(), kThings[i].model)) == KEROSENE_ENTITY_OBJECT) pick[n++] = i;
        if (!n) { logf("shelf: none of its things is in this game"), g_shelfBad = true; return; }
        last = pick[std::min(n - 1, int(rnd01() * float(n)))];
        ShelfJob& j = g_shelfJob;
        j.key = g_api->model_key(C(), kThings[last].model), j.at[0] = here.x, j.at[1] = here.y, j.at[2] = here.z - 4.f, j.drop.store(false), j.state.store(1);
        alignas(16) float mn[8] = {}, mx[8] = {};
        vh::invoke<void>(0x2FAB58182347222Aull, j.key, reinterpret_cast<Any>(mn), reinterpret_cast<Any>(mx));  // GET_MODEL_DIMENSIONS
        if (g_api->post_job(C(), "Belly Shelf", shelfJob, nullptr) != KEROSENE_OK) { j.state.store(0); return; }
        cfit::g_grabbed.store(0.f);
        s.st = Shelf::ASK, s.from = g_now, s.what = kThings[last].kind, s.sips = 0, s.tries = s.again = 0, s.taken = s.loose = s.held = false, s.hold = Hold{}, s.wanted = asked, g_shelfNow = -1;
        memcpy(s.mn, mn, 12), memcpy(s.mx, mx, 12);
        logf("shelf: %s", kThings[last].model), acted("Belly as a Shelf");
        return;
    }
    if (g_shelfJob.state.load() == 3) { g_shelfJob.state.store(0); return shelfAway(); }
    if (s.st == Shelf::ASK && g_shelfJob.state.load() == 2 && !(s.h[0] || s.h[1])) {
        s.h[0] = g_shelfJob.out[0], s.h[1] = g_shelfJob.out[1], g_shelfJob.state.store(0);
        if (alive(s.e())) {
            if (shelfVh().tag) shelfVh().tag(s.e(), kShelfTag);  // (0.73.25) so that the next copy knows it for ours
            leftOnShelf(s.h);
            ENTITY::SET_ENTITY_COLLISION(s.e(), FALSE, FALSE, FALSE), ENTITY::FREEZE_ENTITY_POSITION(s.e(), TRUE);
            const uint64_t key = g_shelfJob.key;
            alignas(16) float mn[8] = {}, mx[8] = {};
            vh::invoke<void>(0x2FAB58182347222Aull, key, reinterpret_cast<Any>(mn), reinterpret_cast<Any>(mx));  // (known for sure now that it is loaded)
            memcpy(s.mn, mn, 12), memcpy(s.mx, mx, 12);
            const float w = mx[0] - mn[0], l = mx[1] - mn[1], h = mx[2] - mn[2];
            logf("shelf: it is %.3f wide, %.3f long, %.3f high", w, l, h);
            if (!(w > 0.005f && w < 0.4f && l > 0.005f && l < 0.4f && h > 0.005f && h < 0.45f)) return shelfAway();
        }
    }
    const bool made = s.h[0] || s.h[1];
    if (made && !alive(s.e())) return shelfAway();
    const bool known = made && (s.st == Shelf::ON || (still && shelfKnown(me)));
    if (s.st == Shelf::ON && s.loose && !still) return shelfFalls(me, "the car sets off");
    const float wide = s.mx[0] - s.mn[0], deep = s.mx[1] - s.mn[1], high = s.mx[2] - s.mn[2];
    const float half = 0.5f * (s.what == 3 ? std::min(deep, high) : high), r = s.what == 3 ? 0.035f : std::min(0.05f, std::max(0.02f, 0.5f * std::min(wide, deep)));
    cfit::g_shelfR.store(r, std::memory_order_relaxed), cfit::g_shelfHalf.store(made ? half : 0.06f, std::memory_order_relaxed), cfit::g_shelfKind.store(s.what, std::memory_order_relaxed);
    if (!sits || !quiet || crash || !fits) {
        if (s.st == Shelf::ON && !fits && sits && quiet && !crash) { if (s.gone < 0) s.gone = g_now; if (g_now - s.gone < 0.6) return; }
        if (s.st == Shelf::ASK) {
            static int told = 0;
            if (told++ < 20) logf("shelf: given up: %s", crash ? "a hard knock" : !sits ? "not seated any more" : !quiet ? "trouble" : "no place on the belly any more");
            if (sits && quiet && !crash && g_now - s.from < 0.8) return;  // (once more)
            if (s.wanted) { const char* why = shelfNo(me, stage, sits, quiet, speed, fits); notifyf("Living Large: %s", crash ? "that was too hard a knock" : why ? why : "that didn't work here: try again"); }
        }
        if (s.st == Shelf::ON) return shelfFalls(me, crash ? "a hard knock" : !sits ? "they got up with it still there" : !quiet ? "trouble" : "no flat place any more");
        return shelfAway();
    }
    s.gone = -1;
    if (upright > 0 && g_now - upright > 1.2) {  // sat up: not a place to put things any more
        if (s.st == Shelf::ASK) return logf("shelf: given up: they sit up (%.0f deg back)", leansBack()), shelfAway();
        if (!s.taken) s.taken = true, s.sipAt = g_now, logf("shelf: they sit up (%.0f deg back): the hand takes it away", leansBack());
    }
    // the hand
    float c[3];
    for (int i = 0; i < 3; ++i) c[i] = cfit::g_shelfAt[i].load(std::memory_order_relaxed);
    const float there = cfit::g_grabbed.load(std::memory_order_relaxed), lies = cfit::g_shelfTip.load(std::memory_order_relaxed);
    auto hand = [&] {
        cfit::g_gesture[0].store(0, std::memory_order_relaxed), cfit::g_gesture[1].store(int(arms::GRAB), std::memory_order_relaxed), cfit::g_handsFree.store(true, std::memory_order_relaxed);
        g_hands.what = 0, g_hands.next = std::max(g_hands.next, g_now + 4.0);
    };
    auto tipOf = [&](float sip) { return -lies * (1.f - sip) + (s.what == 1 ? 0.75f * sip * sip : 0.f); };
    if (s.st == Shelf::ASK) {
        if (g_now - s.from > 8.0) { (void)(s.wanted && (notifyf("Living Large: the hand couldn't get to the belly in this seat"), true)), logAlways("shelf: the hand couldn't get there (%.0f%% of the way, the thing %s)", there * 100.f, made ? "made" : "not made"); return shelfAway(); }
        hand();
        if (known && there > 0.97f) s.st = Shelf::ON, s.from = g_now, s.next = g_now + 12.0 + 14.0 * rnd01(), shelfPut(me, c, tipOf(0), still);
        return;
    }
    {   // steep: the hand stays. A driver puts it away before setting off
        const float fall = cfit::g_shelfFall.load(std::memory_order_relaxed);
        const bool was = s.held;
        s.held = fall > (s.held ? 0.75f : 0.95f);
        if (s.held != was || s.from == g_now) logf("shelf: %.0f deg steep there: %s", fall * 57.3f, s.held ? "the hand stays on it" : "it stands by itself");
        if (s.held && wheel && !still) return logf("shelf: put away: the hand is needed at the wheel"), shelfAway();
    }
    if (s.held || g_now - s.from < 0.5) hand();  // (let go of softly)
    float sip = 0;
    if (s.what != 3 || s.taken) {
        if (s.sipAt < 0 && g_now >= s.next && (!wheel || speed < 0.5f)) s.sipAt = g_now;
        if (s.sipAt > 0) {
            static double held = -1;
            if (there <= 0.97f && held < s.sipAt) { hand(); if (g_now - s.sipAt > 4.0) s.sipAt = -1, s.next = g_now + 20.0; }
            else {
                if (held < s.sipAt) held = g_now;
                const float t = float(g_now - held);
                auto ease = [](float x) { x = std::min(1.f, std::max(0.f, x)); return x * x * x * (x * (6.f * x - 15.f) + 10.f); };
                if (s.taken) {  // empty, or enough of it: gone under the hand
                    logf("shelf: put away after %d", s.sips);
                    return shelfAway();
                }
                sip = ease((t - 0.25f) / 1.1f) * (1.f - ease((t - 2.9f) / 1.1f));
                if (t < 4.2f) hand();
                else {
                    held = -1, s.sipAt = -1, s.next = g_now + (14.0 + 22.0 * rnd01());
                    if (++s.sips >= 5) s.taken = true, s.next = g_now + 10.0;
                }
            }
        }
    } else if (g_now - s.from > 90.0) s.taken = true, s.next = g_now;
    cfit::g_sip.store(sip, std::memory_order_relaxed);
    if (s.what == 1 && sip > 0) for (int i = 0; i < 3; ++i) c[i] = cfit::g_grabAt[i].load(std::memory_order_relaxed);  // (held: where the hand has it)
    shelfPut(me, c, tipOf(s.what == 1 ? sip : 0.f), still && sip <= 0);
}
void worldOver();  // (world.inc)
void shelfOver() {  // everything off, or unloading
    worldOver();
    if (g_shelved.st != Shelf::NO || g_shelfJob.state.load() == 2) shelfAway();
    g_twist[0] = g_twist[1] = 0, g_door = Door{}, cfit::g_torsoTurn.store(0.f), cfit::g_hipTurn.store(0.f), cfit::g_doorTuck.store(0.f), cfit::g_shelfR.store(0.f);
}
