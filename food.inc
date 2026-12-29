// Living Large: food by name (0.61.0), inside namespace fx. The list is foods.inc: every food and drink of the game, with our calories and tastes.
//   calories   by what was eaten, not by the game's points (a bottle of water used to count as 750). The player's own numbers: foods.ini.
//   prices     the game keeps them in a table; its place is at a fixed spot of the image (0x0ABB9AA8 -> +0x30). Only the dollars of food and drink are
//              written, each checked first, and put back at 100 %, with the mod off and when it is unloaded. No price is shared with anything else.
namespace food {
constexpr uint32_t kTableRva = 0x0ABB9AA8u, kCash = 0x7C407083u;
int g_price = 400;                 // percent of the game's own; 100: untouched (0.67.0: 400 by default, up to 1000)
bool g_byItem = true;              // calories by item
int g_wrote = 0, g_strange = 0;  // what is in the table now
uintptr_t g_table = 0;
std::map<std::string, int> g_own;  // foods.ini
uint32_t g_item = 0;               // in their hands now or last, and which time it was taken up
double g_itemAt = -100;
int g_itemRun = 0;

const FoodRow* row(uint32_t id) {
    const FoodRow* e = std::lower_bound(std::begin(kFood), std::end(kFood), id, [](const FoodRow& r, uint32_t i) { return r.id < i; });
    return id && e != std::end(kFood) && e->id == id ? e : nullptr;
}
// (0.69.0) the table's numbers count three quarters: 1000 kcal was a sandwich and a soda. The player's own (foods.ini) as they are.
constexpr float kTableBy = 0.75f;
float kcal(const FoodRow& r) {
    const auto it = g_own.find(r.key);
    return it != g_own.end() ? float(it->second) : std::round(float(r.kcal) * kTableBy);
}
// (0.71.1) The same food again: the game keeps it in the hands from one to the next, so the item alone can't tell them apart. How many
// of it the inventory holds can: one fewer is another one taken. g_next: a new one is on its way, its first bite counts in full.
int g_have = -1;            // how many of g_item the inventory holds; -1: not known
bool g_next = false;
// (0.71.3) By the bites: the game's points one of an item brings, learned (food-points.ini). When the points since it was counted reach
// that, the next bite is another one. Both hands: one item fewer held is another one started too. g_hands: how many are held now.
std::map<uint32_t, float> g_pts = {{0x4406FED0u, 5.0f}, {0x63D38F18u, 20.0f}};  // (apple, candy bar: from the logs of 2026-12-22)
int g_hands = 0, g_handsMost = 0;
void savePts() {  // (0.73.58: by the wide path; the narrow one failed in a folder named with an accent, so nothing learned was ever kept)
    std::ofstream f(wpath(g_dir + "food-points.ini"), std::ios::trunc);
    if (!f) return;
    f << "; Living Large: the game's hunger points one of each food or drink brings, learned while eating (item id = points)\n";
    for (const auto& [id, p] : g_pts) { char b[48]; snprintf(b, sizeof b, "%08X=%.2f\n", id, p); f << b; }
}
void loadPts() {
    for (const auto& [k, v] : readIni(g_dir + "food-points.ini")) {
        const uint32_t id = uint32_t(strtoul(k.c_str(), nullptr, 16));
        const float p = float(atof(v.c_str()));
        if (id && p > 0.05f && p < 400.f) g_pts[id] = p;
    }
}
// (0.73.58) One whole item's points: its own if learned, else those of the same food under another id. The game keeps one food under
// several ids (the apple FRUIT_APPLE_001 under three, the candy bar under four), all with the same points: an apple from another
// shelf is still 5. 0: not known.
float ptsOf(uint32_t id) {
    if (const auto it = g_pts.find(id); it != g_pts.end()) return it->second;
    const FoodRow* r = row(id);
    float least = 0;
    if (r && r->key)
        for (const auto& [k, p] : g_pts)
            if (const FoodRow* o = row(k); o && o->key && !strcmp(o->key, r->key) && (least <= 0 || p < least)) least = p;
    return least;
}
void learnPts(uint32_t id, float p, const char* how) {  // one whole item's points; the least seen (two together would be more)
    if (!id || !(p > 0.05f) || p > 400.f) return;
    const auto it = g_pts.find(id);
    if (it != g_pts.end() && it->second <= p + 0.05f) return;
    g_pts[id] = p;
    logf("food: %08X brings %.2f of the game's points, one of it (%s)", id, p, how);
    savePts();
}
int haveOf(uint32_t id) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!me.valid()) return -1;
    const int inv = INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(me);
    if (inv == 0 || inv == -1) return -1;  // (ids below 0 are real ones: Kerosene's carry.cpp)
    const int n = INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, Hash(id), FALSE);
    return n >= 0 && n < 100000 ? n : -1;
}
void inHand(uint32_t id, double now) {  // called about twice a second while something is in their hands
    if (!id) return;
    const bool fresh = id != g_item || now - g_itemAt > 1.4;
    if (fresh) ++g_itemRun, g_next = false;
    const int have = haveOf(id);
    {  // (0.71.3) both hands
        const Ped p = PLAYER::PLAYER_PED_ID();
        const uint32_t other = p.valid() ? uint32_t(TASK::GET_ITEM_INTERACTION_ITEM_ID(p, FALSE)) : 0;
        const int hands = 1 + (other != 0 && other != id ? 1 : 0) + (other == id ? 1 : 0);
        static uint32_t saidOther = 1;
        static int toldH = 0;
        if (fresh) g_handsMost = 0;
        if (other != saidOther || hands != g_hands) {
            if (toldH < 80) ++toldH, logf("food: in the hands %08X, the other call %08X: %d held%s", id, other, hands, !fresh && hands < g_hands ? ": one done, the next one is another" : "");
            saidOther = other;
        }
        if (!fresh && hands < g_hands) g_next = true;
        g_hands = hands, g_handsMost = std::max(g_handsMost, hands);
    }
    // the thing in the hand itself, a new one for each taken out: what tells when the inventory can't (it may be changed for a bitten one)
    static Entity prop;
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Entity held = me.valid() ? Entity(TASK::_GET_ITEM_INTERACTION_ENTITY_FROM_PED(me, Hash(id))) : Entity{};
    const bool fewer = !fresh && have >= 0 && g_have >= 0 && have < g_have;
    const bool other = !fresh && held.valid() && prop.valid() && held != prop;
    static int told = 0;
    if (have != g_have || fresh || (held.valid() && held != prop)) {
        if (told < 80) ++told, logf("food: %08X in the hands (thing %llX:%llX), %d in the inventory%s%s", id, (unsigned long long)held.a, (unsigned long long)held.b, have,
                                    fewer ? ": another one taken" : "", other ? ": another thing in the hand" : "");
    }
    if (fewer) g_next = true;  // (0.71.3: the thing in the hand stayed the same from one to the other: only logged)
    if (held.valid()) prop = held;
    g_have = have, g_item = id, g_itemAt = now;
}
const char* tasteName(int t) {
    switch (t) {
        case SWEET: return "something sweet"; case SALTY: return "something salty"; case FRIED: return "something fried"; case MEAT: return "a good piece of meat";
        case FRESH: return "something fresh and fruity"; case COFFEE: return "a coffee"; case BAKED: return "something from the bakery"; case FIZZY: return "a cold soda"; case SEAFOOD: return "seafood";
    }
    return "something good";
}

// ---- foods.ini: made once, for the player to change
void loadOwn() {
    const std::string path = g_dir + "foods.ini";
    std::map<std::string, int> all, old;  // (0.69.0) all: the numbers now; old: the table's before 0.69.0, not the player's either
    for (const FoodRow& r : kFood) all.emplace(r.key, int(std::lround(r.kcal * kTableBy))), old.emplace(r.key, r.kcal);
    g_own.clear();
    auto kv = readIni(path);
    bool mine = false;
    for (const auto& e : kv) if (const auto it = all.find(e.first); it != all.end() && strtol(e.second.c_str(), nullptr, 10) != it->second && strtol(e.second.c_str(), nullptr, 10) != old[e.first]) mine = true;
    if (!mine) kv.clear();  // none of the player's own: written again with the numbers now
    if (kv.empty()) {
        std::map<std::string, const char*> name;
        for (const FoodRow& r : kFood) name.emplace(r.key, r.name);
        std::ofstream f(wpath(path), std::ios::trunc);
        f << "# Living Large: kilocalories of every food and drink. Change a number, save, then Tools > Reload Settings Files.\n# Delete this file to get the mod's own numbers back.\n";
        for (const auto& a : all) f << a.first << "=" << a.second << "\n";
        return;
    }
    for (const auto& e : kv) {
        const auto it = all.find(e.first);
        const long v = strtol(e.second.c_str(), nullptr, 10);
        if (it != all.end() && v != it->second && v != old[e.first] && v >= 0 && v <= 10000) g_own[e.first] = int(v);
    }
    if (!g_own.empty()) logf("food: %d calorie value(s) of your own from foods.ini", int(g_own.size()));
}

// ---- prices
struct Table { uintptr_t at = 0; int n = 0; };
bool table(Table& t) {
    uintptr_t root = 0;
    uint16_t n = 0;
    if (!g_base || !rd(g_base + kTableRva, root) || !rd(root + 0x30, t.at) || !rd(root + 0x38, n) || !t.at || (t.at & 7) || n < 1000) return false;
    t.n = n;
    return true;
}
uintptr_t dollarsAt(const Table& t, const FoodCost& c) {  // where the item's price is, everything on the way checked; 0: not as expected
    int lo = 0, hi = t.n - 1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        uint32_t r[10];
        if (!peek(t.at + uintptr_t(mid) * 40, r, sizeof r) || r[0] != r[4]) return 0;
        if (r[0] < c.id) lo = mid + 1;
        else if (r[0] > c.id) hi = mid - 1;
        else {
            const uintptr_t costs = uintptr_t(r[6]) | uintptr_t(r[7]) << 32;
            uint32_t k[12], a[2];
            if (c.cost >= (r[8] & 0xFFFF) || !peek(costs + 48u * c.cost, k, sizeof k) || k[0] != c.kind || !(k[6] & 0xFFFF)) return 0;
            const uintptr_t amounts = uintptr_t(k[4]) | uintptr_t(k[5]) << 32;
            return (amounts & 3) == 0 && peek(amounts, a, sizeof a) && a[0] == kCash ? amounts + 4 : 0;
        }
    }
    return 0;
}
int32_t priceAt(int32_t base, int pct) { return std::max(1, int32_t((int64_t(base) * pct + 50) / 100)); }
constexpr int kLeast = 25, kMost = 1500;  // percent (0.67.0: was 600, so Food Prices above 500 % had no effect)
struct Mix {  // (0.61.0) what makes a price: shops.inc
    int general = 100, here = 100, tax = 0, healthy = 0, off = 0, known = 0;  // off: today's special; known: a regular
    uint16_t special = 0;
    std::map<std::string, int> chains;  // off at these chains
    bool operator==(const Mix& o) const {
        return general == o.general && here == o.here && tax == o.tax && healthy == o.healthy && off == o.off && known == o.known && special == o.special && chains == o.chains;
    }
};
Mix g_mix;             // what is in the table now
bool g_mixed = false;  // the table isn't the game's own
}  // namespace food
namespace shop { int pctOf(const FoodRow* r, const food::Mix& m); food::Mix mixNow(); }
namespace food {
int pctFor(const FoodCost& c, const Mix& m, bool back) { return back ? 100 : shop::pctOf(row(c.id), m); }
bool setPrices(const Mix& m, bool back) {
    Table t;
    if (!table(t)) return false;
    int wrote = 0, strange = 0;
    for (const FoodCost& c : kFoodCost) {
        const uintptr_t at = dollarsAt(t, c);
        int32_t is = 0;
        const int32_t to = priceAt(c.dollars, pctFor(c, m, back));
        // (what stands there must be the game's own price or one of ours)
        if (!at || !rd(at, is) || is < priceAt(c.dollars, kLeast) || is > priceAt(c.dollars, kMost)) { ++strange; continue; }
        if (is != to && !recPut(at, uint32_t(to))) { ++strange; continue; }
        ++wrote;
    }
    static int told = 0;
    if (back) logf("food: %d prices the game's own again, %d not as expected and left alone", wrote, strange);
    else if (strange != g_strange || told++ < 60)
        logf("food: %d prices: %d %% of the game's, district %d %%, appetite +%d %%, known -%d %%, special %s; %d not as expected and left alone", wrote, m.general, m.here, m.tax, m.known,
             m.special ? tasteName(m.special) : "none", strange);
    g_mixed = !back, g_mix = m, g_wrote = wrote, g_strange = strange, g_table = t.at;
    return wrote > 0;
}
void priceTick(double now, bool on) {
    static double next = 0;
    static int fails = 0;
    if (now < next || fails > 60) return;
    next = now + 2.0;
    const Mix want = on ? shop::mixNow() : Mix{};
    // nothing to do with prices at all
    if (want.general == 100 && want.here == 100 && !want.tax && !want.healthy && !want.off && !want.known && want.chains.empty()) return (void)(g_mixed && setPrices(Mix{}, true));
    Table t;
    if (!table(t)) { if (++fails == 60) logf("food: the game's price table isn't where it was: prices stay as they are"); return; }
    if (g_mixed && want == g_mix && t.at == g_table) {
        // loaded anew by the game: a few of them looked at
        bool same = true;
        for (size_t i = 0; i < std::size(kFoodCost); i += std::size(kFoodCost) / 5) {
            const uintptr_t at = dollarsAt(t, kFoodCost[i]);
            int32_t is = 0;
            const int32_t to = priceAt(kFoodCost[i].dollars, pctFor(kFoodCost[i], want, false));
            if (at && rd(at, is) && is == kFoodCost[i].dollars && to != is) same = false;
        }
        if (same) return;
    }
    setPrices(want, false);
}
void pricesBack() { if (g_mixed) setPrices(Mix{}, true); }
void txtPrices(void*, char* o, uint32_t n) {
    if (!g_mixed) return (void)snprintf(o, n, "the game's own");
    const FoodRow *dog = nullptr, *apple = nullptr;
    for (const FoodRow& r : kFood) { if (!strcmp(r.name, "Hot Dog")) dog = &r; if (!strcmp(r.name, "Apple")) apple = &r; }
    snprintf(o, n, "hot dog %d%%, apple %d%% (%d prices)", shop::pctOf(dog, g_mix), shop::pctOf(apple, g_mix), g_wrote);
}
}  // namespace food
