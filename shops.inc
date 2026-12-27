// Living Large: the logic of the shops (0.61.0), inside namespace fx, after food.inc.
//   prices   what a food costs = the general slider x the district x how much they bought today x healthy or not x today's special x how well they are known there.
//            All of it ends in the price table of food.inc, which is put back in one go.
//   places   places.inc: which shop stands where, and how dear its part of the country is. (0.61.0 locked shops outside their hours too: taken out again,
//            the player didn't want a lock of the mod's own; the game's own closing after a crime is still to be found.)
#include "places.inc"
namespace perk { float onTheHouse(int i, int step, int visits, float kc); }
namespace shop {
int g_regular = 100, g_appetite = 100, g_district = 100, g_special = 50, g_healthy = 100;  // how much of each; the special: percent off

// ---- known by name: visits to each place or chain
struct Visits { int count = 0, day = 0; };
std::map<std::string, Visits> g_visits;  // "slot|who|place"
int g_slot = -1, g_day = 1, g_hour = 12, g_who = 0;  // as the tick found them
bool g_visitsDirty = false;
constexpr int kStep[] = {5, 15, 30};
int stepOf(int visits) { return visits >= kStep[2] ? 3 : visits >= kStep[1] ? 2 : visits >= kStep[0] ? 1 : 0; }
std::string keyOf(const std::string& place) { return std::to_string(g_slot) + "|" + std::to_string(g_who) + "|" + place; }
void ageVisits(Visits& v, int day) {  // a week away: one step down
    if (v.day > day) v.day = day;  // (an older save)
    while (day - v.day >= 7 && v.count > 0) v.day += 7, v.count = stepOf(v.count) >= 2 ? kStep[stepOf(v.count) - 2] : 0;
}
int knownAt(const std::string& place) {  // 0 to 3
    if (place.empty()) return 0;
    const auto it = g_visits.find(keyOf(place));
    if (it == g_visits.end()) return 0;
    ageVisits(it->second, g_day);
    return stepOf(it->second.count);
}
void loadVisits() {
    g_visits.clear();
    std::ifstream f(wpath(g_dir + "visits.csv"));
    std::string line;
    while (std::getline(f, line) && g_visits.size() < 5000) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        Visits v;
        int at = 0;
        if (sscanf(line.c_str(), "%d,%d,%n", &v.count, &v.day, &at) >= 2 && at > 0 && size_t(at) < line.size() && v.count > 0 && v.count < 100000 && v.day >= 0) g_visits[line.substr(size_t(at))] = v;
    }
}
void saveVisits() {
    if (!g_visitsDirty) return;
    g_visitsDirty = false;
    std::ofstream f(wpath(g_dir + "visits.csv"), std::ios::trunc);
    for (const auto& v : g_visits) if (v.second.count > 0) f << v.second.count << "," << v.second.day << "," << v.first << "\n";
}
// (0.73.55) The visits go by the slot that was loaded. A save into another slot takes them along: that slot's are now these.
// (Saved from slot 14 into slot 15, slot 15 had kept the counts it had when it was last loaded.)
void forgetVisits(int slot) {
    const std::string pre = std::to_string(slot) + "|";
    for (auto it = g_visits.begin(); it != g_visits.end();) it = it->first.compare(0, pre.size(), pre) == 0 ? g_visits.erase(it) : std::next(it);
    g_visitsDirty = true;
}
void keepVisits(int from, int to) {
    if (from == to || to < 0) return;
    forgetVisits(to);
    const std::string pre = std::to_string(from) + "|", now = std::to_string(to) + "|";
    std::vector<std::pair<std::string, Visits>> add;
    for (const auto& v : g_visits) if (v.first.compare(0, pre.size(), pre) == 0) add.push_back({now + v.first.substr(pre.size()), v.second});
    for (const auto& a : add) g_visits[a.first] = a.second;
    saveVisits();
}
// the chain a food is from, by the game's name of it
const char* chainOf(const char* key) {
    static const char* const kChain[][2] = {{"BURGERSHOT", "Burger Shot"}, {"PEEWEES", "Peewees"}, {"HANKS", "Hank's Waffles"}, {"CHACEYS", "Chacey's"}, {"POLLO", "Pollo"},
                                            {"FLAMINGOS", "Flamingo's Ice Cream"}, {"FRANKS", "Frank's"}, {"MARBLES", "Marbles"}};
    for (const auto& c : kChain) if (strstr(key, c[0])) return c[1];
    return nullptr;
}

// ---- places
const Place* nearest(float x, float y, float within, float* dist = nullptr) {
    const Place* best = nullptr;
    float d = within * within;
    for (const Place& p : kPlaces) {
        const float dx = p.x - x, dy = p.y - y, dd = dx * dx + dy * dy;
        if (dd < d) d = dd, best = &p;
    }
    if (dist) *dist = std::sqrt(d);
    return best;
}
// ---- prices
const Place* g_near = nullptr;  // within reach of the counter
int g_level = 100;              // of the district
const char* g_area = "";
int g_bought[2] = {}, g_boughtDay[2] = {-1, -1};  // foods taken today, each character
constexpr int kFree = 4;                          // so many are nobody's business
int appetitePct(int bought) { return std::min(50, std::max(0, bought - kFree) * 5); }
uint16_t specialOf(int day, int slot) {  // each taste once in nine days
    static const uint16_t kAll[] = {FRIED, FRESH, SWEET, MEAT, COFFEE, SEAFOOD, BAKED, SALTY, FIZZY};
    const int d = std::max(0, day) + std::max(0, slot) * 4;
    return kAll[(d * 4 + d / 9) % 9];
}
int healthyPct(uint16_t taste) { return taste & FRESH ? 30 : taste & (FRIED | SWEET | FIZZY) ? -10 : 0; }
int regularPct(int step) { return step * 5; }
food::Mix mixNow() {
    food::Mix m;
    m.general = std::max(50, std::min(1000, food::g_price));
    m.healthy = g_healthy;
    m.special = g_special > 0 ? specialOf(g_day, g_slot) : uint16_t(0), m.off = g_special;
    m.here = 100 + (g_level - 100) * g_district / 100;
    m.tax = appetitePct(g_boughtDay[g_who] == g_day ? g_bought[g_who] : 0) * g_appetite / 100;
    m.known = g_regular > 0 && g_near ? regularPct(knownAt(g_near->name)) * g_regular / 100 : 0;
    if (g_regular > 0) {  // the chains they are known at, wherever they buy
        const std::string pre = keyOf("");
        for (const auto& v : g_visits) {
            if (v.second.count < kStep[0] || v.first.compare(0, pre.size(), pre)) continue;
            const std::string name = v.first.substr(pre.size());
            if (const int step = knownAt(name)) m.chains[name] = regularPct(step) * g_regular / 100;
        }
    }
    return m;
}
int pctOf(const FoodRow* r, const food::Mix& m) {
    double by = m.general * (m.here / 100.0) * (1 + m.tax / 100.0);
    int known = m.known;
    if (r) {
        by *= 1 + healthyPct(r->taste) * m.healthy / 10000.0;
        if (r->taste & m.special) by *= 1 - m.off / 100.0;
        if (const char* c = m.chains.empty() ? nullptr : chainOf(r->key))
            if (const auto it = m.chains.find(c); it != m.chains.end()) known = std::max(known, it->second);
    }
    return std::max(food::kLeast, std::min(food::kMost, int(std::lround(by * (1 - known / 100.0)))));
}
// something to eat or drink newly in their hands: bought, unless at home
void taken(uint32_t item, double now, bool home) {
    static uint32_t last = 0;
    static double at = -1e9;
    const bool again = item == last && now - at < 60.0;
    last = item, at = now;
    const FoodRow* r = food::row(item);
    if (again || home || !r) return;
    if (g_boughtDay[g_who] != g_day) g_boughtDay[g_who] = g_day, g_bought[g_who] = 0;
    if (r->taste || r->kcal > 0) ++g_bought[g_who];  // (water is free of it)
    const char* chain = chainOf(r->key);
    const std::string place = chain ? chain : g_near ? g_near->name : "";
    if (place.empty()) return;
    static std::map<std::string, int> when;  // one visit in three hours of the game
    const std::string key = keyOf(place);
    const int hour = g_day * 24 + g_hour;
    const auto it = when.find(key);
    if (it != when.end() && hour >= it->second && hour - it->second < 3) return;
    when[key] = hour;
    Visits& v = g_visits[key];
    if (v.count) ageVisits(v, g_day);
    const int was = stepOf(v.count);
    ++v.count, v.day = g_day, g_visitsDirty = true;
    saveVisits();
    if (const float free = perk::onTheHouse(g_who == 1 ? 0 : 1, stepOf(v.count), v.count, food::kcal(*r))) {
        logf("perks: on the house at %s: another %s, %.0f kcal", place.c_str(), r->name, free), acted("On the House");
        if (on(NOTICES)) newsf(news::TOAST, "Living Large: on the house at %s: another %s", place.c_str(), r->name);
    }
    logf("shops: visit %d to %s, %d thing(s) bought today", v.count, place.c_str(), g_bought[g_who]);
    if (stepOf(v.count) > was && g_regular > 0 && on(NOTICES)) newsf(news::TOAST, "Living Large: they know you at %s now: %d%% off", place.c_str(), regularPct(stepOf(v.count)) * g_regular / 100);
}
void priceWhere(float x, float y) {  // about every two seconds
    g_near = nullptr;
    if (const Place* p = nearest(x, y, 30.f)) if (p->kind != P_NONE) g_near = p;
    static int next = 100, seen = 0;
    const Place* a = nearest(x, y, 700.f);
    const int level = a ? a->level : 80;
    seen = level == next ? seen + 1 : 0, next = level;
    if (seen >= 2) g_level = level, g_area = a ? a->area : "out in the country";  // (not back and forth on a border)
}
void specialTick(bool may) {
    static int told = -1;
    if (g_special <= 0 || !may || g_hour < 7 || g_hour >= 12 || told == g_day * 16 + g_slot) return;
    told = g_day * 16 + g_slot;
    if (on(NOTICES)) newsf(news::TOAST, "Living Large: special of the day: %s, %d%% off", food::tasteName(specialOf(g_day, g_slot)), g_special);
}

void tick(const Ped& me, int who, int slot, int day, int hour, bool full, bool scene) {  // looks once a second
    g_who = who == JASON ? 1 : 0, g_slot = slot, g_day = day, g_hour = hour;
    static double next = 0;
    if (g_now < next) return;
    next = g_now + 1.0;
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    if (!std::isfinite(at.x + at.y + at.z)) return;
    static int turn = 0;
    if (++turn % 2) priceWhere(at.x, at.y);
    specialTick(full && !scene);
}
// for perks: how many places know them for 15 visits or more, and whether one of them stands within 60 m
void knownPlaces(float x, float y, int& places, bool& nearby) {
    places = 0, nearby = false;
    const std::string pre = keyOf("");
    for (const auto& v : g_visits) {
        if (v.second.count < kStep[1] || v.first.compare(0, pre.size(), pre)) continue;
        const std::string name = v.first.substr(pre.size());
        if (knownAt(name) < 2) continue;
        ++places;
        for (const Place& p : kPlaces) if (!nearby && name == p.name && std::hypot(p.x - x, p.y - y) < 60.f) nearby = true;
    }
}

// ---- rows
void txtHere(void*, char* o, uint32_t n) {
    if (!food::g_mixed) return (void)snprintf(o, n, "the game's own prices");
    const food::Mix& m = food::g_mix;
    char k[48] = "";
    if (m.known) snprintf(k, sizeof k, ", known here -%d%%", m.known);
    snprintf(o, n, "%s %+d%%, appetite +%d%%%s", *g_area ? g_area : "here", m.here - 100, m.tax, k);
}
void txtSpecial(void*, char* o, uint32_t n) {
    if (g_special > 0) snprintf(o, n, "%s, %d%% off", food::tasteName(specialOf(g_day, g_slot)), g_special);
    else snprintf(o, n, "off");
}
void txtRegular(void*, char* o, uint32_t n) {
    const std::string pre = keyOf("");
    std::string best;
    int most = 0, places = 0;
    for (auto& v : g_visits) {
        if (v.first.compare(0, pre.size(), pre)) continue;
        ageVisits(v.second, g_day);
        if (v.second.count > 0) ++places;
        if (v.second.count > most) most = v.second.count, best = v.first.substr(pre.size());
    }
    if (!most) return (void)snprintf(o, n, "nowhere yet");
    snprintf(o, n, "%s: %d visit%s, %d%% off (%d place%s)", best.c_str(), most, most == 1 ? "" : "s", regularPct(stepOf(most)) * g_regular / 100, places, places == 1 ? "" : "s");
}
}  // namespace shop
