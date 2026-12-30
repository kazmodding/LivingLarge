// Living Large: somebody in the street made bigger, as a test (0.53.0). People in the city have the same body controls as Lucia and Jason (51 or 52 of them, read in
// the running game on 2026-12-21), so the same sliders should do. One at a time, by hand, only adults of npc_adults.inc; given back on the second press, when the
// mod is switched off and when it unloads. Nothing is kept.
#include "npc_adults.inc"
struct NpcTry { Hold h; uint32_t ecs = 0; int whose = -1; Vec want; double from = 0, look = 0; bool told = false; } g_npc;
int npcSex(uintptr_t obj) {  // LUCIA for a woman's body, JASON for a man's; -1: not on the list, left alone
    uint32_t model = 0;
    const uintptr_t m = modelRecord(obj);
    if (!m || !rd(m + 104, model) || !model) return -1;
    if (std::binary_search(std::begin(kWomen), std::end(kWomen), model)) return LUCIA;
    if (std::binary_search(std::begin(kMen), std::end(kMen), model)) return JASON;
    return -1;
}
bool npcThere() {
    uint32_t e = 0;
    return g_npc.h.ped && modelRecord(g_npc.h.ped) == g_npc.h.model && rd(g_npc.h.ped + kEcsOff, e) && e == g_npc.ecs;
}
void npcBack(const char* why) {
    if (!g_npc.h.ped) return;
    if (npcThere()) restoreHold(g_npc.h, storeOf(g_npc.h.ped));
    logf("bigger person: over (%s)", why);
    g_npc = NpcTry{};
}
void npcTick(const Ped& me) {
    if (g_npcAsk) {
        g_npcAsk = false;
        if (g_npc.h.ped) { npcBack("asked"); return notifyf("Living Large: they have their own body back"); }
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
        float near_ = 12.f, passed = 12.f;  // passed: the closest one who is left alone (0.53.1: said, no longer silent)
        Ped best;
        fx::forNearby(me, [&](const Ped& e) {
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
            const float d = std::sqrt((q.x - at.x) * (q.x - at.x) + (q.y - at.y) * (q.y - at.y) + (q.z - at.z) * (q.z - at.z));
            if ((d >= near_ && d >= passed) || whoOf(e) >= 0 || PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE)) return false;
            if (npcSex(guardedResolve(e.a, e.b)) >= 0) { if (d < near_) near_ = d, best = e; }
            else if (d < passed) passed = d;
            return false;
        });
        if (!best.valid()) return notifyf(passed < 12.f ? "Living Large: nobody here is on the list of adults it may change: try the street" : "Living Large: nobody within 12 metres: walk up to an adult on foot");
        NpcTry n;
        n.h.ped = guardedResolve(best.a, best.b), n.h.model = modelRecord(n.h.ped), n.h.store = storeOf(n.h.ped), n.whose = npcSex(n.h.ped);
        Vec now;
        if (!rd(n.h.ped + kEcsOff, n.ecs) || !n.h.store || !readDofs(n.h.store, now) || !g_body[n.whose].s.ok) return notifyf("Living Large: this person's body can't be read: try another");
        syncOwn(n.h, now);
        const ShapeFile& to = g_body[n.whose].s;  // the body at Max of the same sex, 70 % of the way
        for (auto& kv : now) {
            const auto it = to.abs.find(kv.first);
            if (kindOf(kv.first) != K_MUSCLE && it != to.abs.end()) n.want[kv.first] = clampCtl(lerp(kv.second, it->second, 0.7f));
        }
        n.from = g_now;
        logf("bigger person: a %s %.1f m away, %d controls, fat %.2f, asked for %d changes", n.whose == LUCIA ? "woman" : "man", near_, int(now.size()), fatIndex(fatOnly(now)), int(n.want.size()));
        g_npc = std::move(n);
        if (passed < near_) logf("bigger person: somebody closer (%.1f m) isn't on the list of adults", passed);
        notifyf("Living Large: a %s %.0f m away is bigger now%s. Press it again to undo", g_npc.whose == LUCIA ? "woman" : "man", near_, passed < near_ ? " (somebody closer isn't on the list of adults)" : "");
    }
    if (!g_npc.h.ped || g_now < g_npc.look) return;
    g_npc.look = g_now + 0.25;
    if (!npcThere()) return npcBack("they are gone");
    const uintptr_t s = storeOf(g_npc.h.ped);
    Vec now;
    if (!s || !readDofs(s, now)) return;
    g_npc.h.store = s;
    if (!g_npc.told && g_now - g_npc.from > 3.0) {
        int holds = 0;
        for (auto& w : g_npc.want) holds += now.count(w.first) && std::fabs(now[w.first] - w.second) < 1e-3f;
        g_npc.told = true, logf("bigger person: after 3 s %d of %d changes hold, fat %.2f, %d left to the game", holds, int(g_npc.want.size()), fatIndex(fatOnly(now)), int(g_npc.h.letGo.size()));
    }
    syncOwn(g_npc.h, now);
    applyHold(g_npc.h, s, now, g_npc.want);
}
// ---- the whole city (0.54.0): everybody with an adult body, each with a weight and a figure of their own. Off until City: People is above 0.
#include "city_math.inc"
int g_cityShare = 50, g_cityMost = 100;  // percent of the people, percent of the body at Max
int g_cityWho = 0;  // (0.54.1) 0 everyone, 1 men, 2 women
int g_cityGen = 0;
bool cityFor(int whose) { return g_cityWho == 0 || whose == (g_cityWho == 1 ? JASON : LUCIA); }
struct CityPed { Hold h; uint32_t ecs = 0; int whose = -1; uint32_t seed = 0; int gen = -1; double next = 0; int tries = 0; };
std::vector<CityPed> g_city;  // by place in the ped pool
int g_cityAt = 0, g_cityNow = 0, g_citySeen = 0, g_cityIn = 0, g_cityAdults = 0, g_cityTold = 0;
double g_cityNext = 0, g_cityWorst = 0, g_citySaid = 0;
bool g_cityBusy = false, g_npcRest = false, g_cityRides = false;
double g_cityNewAt = 0;
bool cityThere(const CityPed& p) {
    uint32_t e = 0;
    return p.h.ped && modelRecord(p.h.ped) == p.h.model && rd(p.h.ped + kEcsOff, e) && e == p.ecs;
}
void cityBack(const char* why) {  // everybody their own body again
    int n = 0;
    for (auto& p : g_city) if (!p.h.written.empty() && cityThere(p)) restoreHold(p.h, storeOf(p.h.ped)), ++n;
    if (n) logf("city: %d people have their own body back (%s)", n, why);
    g_city.clear(), g_cityAt = 0, g_cityBusy = false, g_cityNow = 0, g_cityIn = 0, g_cityAdults = 0;
}
void cityTick() {
    if (g_cityShare <= 0) { if (g_cityBusy) cityBack("switched off"); return; }
    if (g_now < g_cityNext || !g_main.ped) return;
    g_cityBusy = true;
    const int64_t began = perf::ticks();
    uintptr_t vt = 0, pool = 0, arr = 0;
    uint32_t stride = 0;
    if (!rd(g_main.ped, vt) || !rd(g_base + kPedPoolRva, pool) || !rd(pool, arr) || !rd(pool + 8, stride) || stride < 0x100 || stride > 0x10000) return;
    const int end = std::min(poolPlaces(arr, stride), 4096);
    if (int(g_city.size()) < end) g_city.resize(size_t(std::max(0, end)));
    int i = g_cityAt;
    if (i == 0) g_cityIn = 0, g_cityAdults = 0;
    for (; i < end; ++i) {
        if ((i & 7) == 7 && perf::msOf(perf::ticks() - began) > 0.3) break;
        CityPed& p = g_city[size_t(i)];
        const uintptr_t obj = poolObject(arr, stride, i);
        uintptr_t v = 0;
        uint32_t ecs = 0;
        if (!rd(obj, v) || v != vt || !rd(obj + kEcsOff, ecs) || !ecs) { if (p.h.ped) p = CityPed{}; continue; }
        const uintptr_t m = modelRecord(obj);
        if (p.h.ped != obj || p.ecs != ecs || p.h.model != m) {  // somebody new in this place
            p = CityPed{};
            p.h.ped = obj, p.h.model = m, p.ecs = ecs, p.whose = npcSex(obj);
            uint32_t model = 0;
            rd(m + 104, model);
            p.seed = std::binary_search(std::begin(kStory), std::end(kStory), model) ? cityMix(model) : cityMix(ecs * 31u ^ model);
        }
        if (p.whose < 0 || obj == g_main.ped || obj == g_npc.h.ped || !g_body[p.whose].s.ok) continue;
        bool ours = false;  // Lucia and Jason and their doubles have theirs already
        for (auto& t : g_twins) ours = ours || t.ped == obj;
        for (auto& t : g_others) ours = ours || t.ped == obj;
        if (ours) continue;
        g_cityAdults += cityFor(p.whose);
        const bool in = !p.h.written.empty();
        if (g_now < p.next && p.gen == g_cityGen) { g_cityIn += in; continue; }
        CityBody b = cityBody(p.seed, g_cityShare, g_cityMost);
        b.in = b.in && cityFor(p.whose);  // (those no longer chosen get their own body back below)
        p.next = g_now + 1.5 + 0.5 * cityRnd(p.seed, 3);
        if (!b.in) { if (in) restoreHold(p.h, storeOf(obj)); p.gen = g_cityGen; continue; }
        if (!in && (g_npcRest || g_cityRides || g_now < g_cityNewAt)) { p.gen = g_cityGen, p.next = g_now + 0.1; continue; }  // (0.54.2) not a whole street at once
        const uintptr_t s = storeOf(obj);
        Vec now;
        if (!s || !readDofs(s, now)) { p.next = g_now + (++p.tries < 10 ? 0.3 : 2.0); g_cityIn += in; continue; }  // (not dressed yet)
        p.h.store = s, p.gen = g_cityGen;
        syncOwn(p.h, now);
        applyHold(p.h, s, now, cityWant(p.h.own, g_body[p.whose].s.abs, b));
        ++g_cityIn;
        if (!in) g_cityNewAt = g_now + 0.05;
        if (perf::msOf(perf::ticks() - began) > 0.3) { ++i; break; }
    }
    g_cityWorst = std::max(g_cityWorst, perf::msOf(perf::ticks() - began));
    if (i < end) { g_cityAt = i; return; }
    g_cityAt = 0, g_cityNext = g_now + 0.2, g_cityNow = g_cityIn, g_citySeen = g_cityAdults;
    if (g_now - g_citySaid > (g_cityTold < 5 ? 10.0 : 120.0) && g_cityTold < 60) {
        ++g_cityTold, g_citySaid = g_now;
        logf("city: %d of %d %s have a body of ours (share %d%%, heaviest %d%%); at most %.2f ms in an update", g_cityNow, g_citySeen, g_cityWho == 0 ? "adults" : g_cityWho == 1 ? "men" : "women", g_cityShare, g_cityMost, g_cityWorst);
        g_cityWorst = 0;
    }
}
// ---- body physics for those within a few metres (0.54.0; the user's wish: with a switch, and only within 5 m). The places are cfit::g_npcSlots.
bool g_npcPhys = true;
int g_npcZone = 5;  // metres
int g_npcMoving = 0;
// Under 12 frames a second for a while (a crowd coming in outside a door): nobody new is changed and the physics rests until it is back over 14 (0.54.2).
void npcRestTick(const Ped& me, float dt) {
    // (0.54.3, the user's rule) in a vehicle nobody new is changed: streets go by too fast for it. Those changed keep their body.
    const bool rides = g_cityShare > 0 && fx::alive(me) && PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE;
    static int rode = 0;
    if (rides != g_cityRides && rode < 40) ++rode, logf("city: %s", rides ? "in a vehicle: nobody new is changed" : "out of the vehicle: going on");
    g_cityRides = rides;
    static float mean = 0.05f;
    static double since = 0;
    static int told = 0;
    if (!(dt > 0 && dt < 1.f)) return;
    mean += (dt - mean) * (1.f - std::exp(-dt / 0.7f));
    if (!g_npcRest) { if (mean > 1.f / 12.f) { g_npcRest = true, since = g_now; if (told++ < 40) logf("city: %.1f frames a second: the people rest", 1.f / mean); } }
    else if (mean > 1.f / 14.f) since = g_now;
    else if (g_now - since > 2.0) { g_npcRest = false; if (told < 40) logf("city: %.1f frames a second: going on", 1.f / mean); }
}
void npcCrowd(const Ped& me, std::vector<Ped>& out) {  // as fx::forNearby, without asking the game about each
    alignas(16) uint64_t buf[8] = {};
    PED::GET_PED_NEARBY_PEDS(me, reinterpret_cast<Any>(buf), -1);
    uint64_t count = 0;
    if (!rd(buf[0] + 16, count) || count == 0 || count > 512) return;
    for (uint64_t i = 0; i < count; ++i) {
        Ped e;
        if (!rd(buf[0] + (5 + i * 2) * 8, e.a) || !rd(buf[0] + (6 + i * 2) * 8, e.b)) return;
        if (e.valid() && e != me) out.push_back(e);
    }
}
void npcLet(cfit::NpcSlot& s) { s.live.store(0, std::memory_order_release), s.ped = s.skel = 0, s.in = 0, s.wanted = s.half = false, s.freeAt = g_now + 0.25; }  // (a pose thread may still be at it: not used again at once)
void npcPhysOff() { for (auto& s : cfit::g_npcSlots) if (s.ped) npcLet(s); g_npcMoving = 0; }
bool npcBind(cfit::NpcSlot& s, uintptr_t ped, int whose) {
    cfit::Skel sk;
    Vec now;
    uint32_t ecs = 0;
    if (!rd(ped + kEcsOff, ecs) || !readDofs(storeOf(ped), now) || !cfit::openSkel(ped, sk)) return false;
    const float part = std::min(1.f, std::max(0.f, (fatIndex(now) - 0.20f) / 1.05f));  // the slim: nothing; as heavy as the body at Max: all of it
    if (part < 0.04f) return false;
    const int stage = std::min(kStages - 1, kVanillaMax + 1 + int(part * float(kStages - 2 - kVanillaMax) + 0.5f));
    new (&s.k) cfit::SkelSet();  // (in its place: far too large for the stack)
    s.swing = cfit::Swing{}, s.swing.skel = sk.obj;
    cfit::SkelSet& k = s.k;
    k.npc = true, k.skel = sk.obj, k.sig = sk.sig, k.count = sk.count, k.whom = whose == JASON ? 0 : 1;
    rd(sk.obj + 0x1D0, k.rig);
    cfit::addBelly(sk, k, cfit::stageBelly(whose, stage), &s.swing);
    s.ped = ped, s.skel = sk.obj, s.ecs = ecs, s.whose = whose, s.stage = stage, s.part = part, s.in = 0, s.wanted = s.half = true, s.look = g_now + 0.5;
    return true;
}
bool npcBind2(cfit::NpcSlot& s) {  // the rest, an update later (0.54.1): both at once took 5 ms
    cfit::Skel sk;
    cfit::SkelSet& k = s.k;
    s.half = false;
    if (!cfit::openSkel(s.ped, sk) || sk.obj != s.skel || sk.sig != k.sig || sk.count != k.count) return false;
    cfit::addBobs(sk, k, cfit::stagePhys(s.whose, s.stage, &ShapeFile::chest), cfit::stagePhys(s.whose, s.stage, &ShapeFile::butt), cfit::stageLimbs(s.whose, s.stage), &s.swing, false, s.part);
    if (!k.nw && !k.nb) return false;
    k.watch = -1;
    s.belly = k.belly;
    for (int g = 0; g < cfit::kGroups; ++g) s.amt[g] = k.bAmt[g];
    k.belly *= 0.02f;
    for (float& a : k.bAmt) a *= 0.02f;
    s.live.store(sk.obj, std::memory_order_release);
    return true;
}
void npcPhysTick(const Ped& me, float dt) {
    static double next = 0, said = 0;
    static int told = 0;
    static double bindMost = 0, bind2Most = 0, listMost = 0;
    static bool faultSaid = false;
    if (cfit::g_npcFault.load() || cfit::g_fault.load()) {
        if (!faultSaid) faultSaid = true, npcPhysOff(), logf("people's physics: a fault while posing: off until restart");
        return;
    }
    static int gen = 0;  // other weights: their physics by the new one, once they have it
    static uintptr_t tried = 0;
    static double anew = 0;
    if (gen != g_cityGen || tried != g_npc.h.ped) gen = g_cityGen, tried = g_npc.h.ped, anew = g_now + 1.0;
    if (anew > 0 && g_now >= anew) anew = 0, npcPhysOff(), next = g_now + 0.3;
    static std::map<uintptr_t, double> later;  // the slim, and those not to be bound yet: looked at again after a while
    bool startedNow = false;  // one piece of work in an update
    // Who is close (0.54.2): the list once in 0.4 s, then a few of them in each update. All at once, four times a second, took 5 to 10 ms in a crowd.
    static std::vector<Ped> crowd;
    static size_t crowdAt = 0;
    static std::vector<std::pair<float, uintptr_t>> near_;
    static bool listed = false;
    if (g_npcPhys && !g_npcRest && !listed && g_now >= next) {
        const int64_t t = perf::ticks();
        crowd.clear(), near_.clear(), crowdAt = 0, listed = true;
        npcCrowd(me, crowd);
        listMost = std::max(listMost, perf::msOf(perf::ticks() - t));
    } else if (listed && crowdAt < crowd.size()) {
        const int64_t t = perf::ticks();
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
        while (crowdAt < crowd.size() && perf::msOf(perf::ticks() - t) < 0.25) {
            const Ped e = crowd[crowdAt++];
            if (!ENTITY::DOES_ENTITY_EXIST(e)) continue;
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
            const float d = std::sqrt((q.x - at.x) * (q.x - at.x) + (q.y - at.y) * (q.y - at.y) + (q.z - at.z) * (q.z - at.z));
            if (!(d < float(g_npcZone))) continue;
            const uintptr_t obj = guardedResolve(e.a, e.b);
            bool ours = !obj || obj == g_main.ped || npcSex(obj) < 0;
            for (auto& o : g_twins) ours = ours || o.ped == obj;
            for (auto& o : g_others) ours = ours || o.ped == obj;
            if (!ours) near_.push_back({d, obj});
        }
    } else if (listed) {
        listed = false, next = g_now + 0.4;
        for (auto& s : cfit::g_npcSlots) s.wanted = false;
        std::sort(near_.begin(), near_.end());
        for (auto it = later.begin(); it != later.end();) it = g_now > it->second ? later.erase(it) : std::next(it);
        int places = 0;
        for (auto& n : near_) {
            cfit::NpcSlot *has = nullptr, *free = nullptr;
            for (auto& s : cfit::g_npcSlots) { if (s.ped == n.second) has = &s; else if (!s.ped && !free && g_now >= s.freeAt) free = &s; }
            if (!has && later.count(n.second)) continue;
            if (++places > cfit::kNpcMost) break;
            if (has) { has->wanted = true; continue; }
            if (!free || startedNow) continue;  // one new one at a time
            const int64_t t = perf::ticks();
            startedNow = npcBind(*free, n.second, npcSex(n.second));
            bindMost = std::max(bindMost, perf::msOf(perf::ticks() - t));
            if (!startedNow) later[n.second] = g_now + 3.0;
        }
    }
    if (!g_npcPhys || g_npcRest) {
        for (auto& s : cfit::g_npcSlots) s.wanted = false;
        listed = false, later.clear();
    }
    int moving = 0;
    for (auto& s : cfit::g_npcSlots) {
        if (!s.ped) continue;
        if (g_now >= s.look || !s.wanted) {  // still the same person, in the same clothes
            s.look = g_now + 0.5;
            uint32_t e = 0;
            cfit::Skel sk;
            if (!rd(s.ped + kEcsOff, e) || e != s.ecs || !cfit::openSkel(s.ped, sk) || sk.obj != s.skel || sk.sig != s.k.sig || sk.count != s.k.count) { npcLet(s); continue; }
        }
        if (s.half) {
            const int64_t began = perf::ticks();
            const bool ok = !startedNow && npcBind2(s);
            if (startedNow) continue;
            startedNow = true, bind2Most = std::max(bind2Most, perf::msOf(perf::ticks() - began));
            if (!ok) { later[s.ped] = g_now + 3.0, npcLet(s); continue; }
        }
        s.in += ((s.wanted ? 1.f : 0.f) - s.in) * (1.f - std::exp(-dt / 0.15f));
        if (!s.wanted && s.in < 0.02f) { npcLet(s); continue; }  // (faded out before they are let go: nothing stays where the swing had it)
        const float by = std::max(0.01f, s.in);
        s.k.belly = s.belly * by;
        for (int g = 0; g < cfit::kGroups; ++g) s.k.bAmt[g] = s.amt[g] * by;
        ++moving;
    }
    g_npcMoving = moving;
    if (moving && g_now - said > (told < 5 ? 10.0 : 120.0) && told < 60) {
        ++told, said = g_now;
        const int n = cfit::g_npcPoses.exchange(0);
        const int64_t ns = cfit::g_npcPoseNs.exchange(0);
        logf("people's physics: %d within %d m move; %.0f us a pose, at most %.2f and %.2f ms to start one, %.2f for the list", moving, g_npcZone, n ? double(ns) / n * 0.001 : 0.0, bindMost, bind2Most, listMost);
        bindMost = bind2Most = listMost = 0;
    }
}
void txtCity(void*, char* out, uint32_t cap) {
    if (g_cityShare <= 0) snprintf(out, cap, "Off");
    else snprintf(out, cap, "%d of %d", g_cityNow, g_citySeen);
}
void makeCity(void* c, KeroMenu main) {
    const KeroMenu page = g_api->menu_create(c, "Living Large City");
    g_api->add_link(c, main, "City", "Weights and figures of their own for the people of Vice City.", page);
    std::vector<KeroItem> saved;
    saved.push_back(g_api->add_int(c, page, "People", "Percent. How many of the adults around get a weight and a figure of their own, on top of the body the game gave them. The rest stay as they are. 0: off, and everybody has their own body back.",
                                   g_cityShare, 0, 100, 5, "%d%%", [](void*, int32_t v) { g_cityShare = std::max(0, std::min(100, v)), ++g_cityGen, g_cityNext = 0; }, nullptr));
    static const char* const kWho[3] = {"Everyone", "Men Only", "Women Only"};
    saved.push_back(g_api->add_list(c, page, "Who", "Whose weight changes. The others have their own body back. Body Physics below goes by weight alone, for everyone.", kWho, 3, g_cityWho,
                                    [](void*, int32_t v) { g_cityWho = std::max(0, std::min(2, v)), ++g_cityGen, g_cityNext = 0; }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Heaviest", "Percent of the body at Max. How heavy the heaviest of them can be. Most are well below it, a few come close. "
                                   "Over 100: past the body at Max, 200 twice as far from their own body (0.73.51).",
                                   g_cityMost, 10, 200, 5, "%d%%", [](void*, int32_t v) { g_cityMost = std::max(10, std::min(200, v)), ++g_cityGen, g_cityNext = 0; }, nullptr));
    g_api->add_info(c, page, "Changed Now", "Of the adults the game has loaded near you. Nobody new changes while you are in a vehicle.", txtCity, nullptr);
    g_api->add_header(c, page, "Physics");
    saved.push_back(g_api->add_toggle(c, page, "Body Physics for People", "Belly, chest, butt and thighs of heavier people close to you swing as they move, by how heavy they are. Off: no work at all for it.", g_npcPhys ? 1 : 0,
                                      [](void*, int32_t v) { g_npcPhys = v != 0; }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Physics Zone", "Metres. Only people this close to you, and never more than the 12 nearest of them.", g_npcZone, 1, 10, 1, "%d m", [](void*, int32_t v) { g_npcZone = std::max(1, std::min(10, v)); }, nullptr));
    g_api->add_info(c, page, "Moving Now", "People whose bodies swing at the moment.", [](void*, char* out, uint32_t cap) { snprintf(out, cap, "%d", g_npcMoving); }, nullptr);
    for (KeroItem i : saved) g_api->item_set_saved(c, i, 1);
}
