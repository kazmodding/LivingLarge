// Living Large's calories and scale (namespace life), included into lifestyle.inc (0.32.0).
//
// The game's fitness record has a calorie balance of the day (S+16: 100 and more is the phone's "calorie excess"). Every rise of it is
// something eaten or drunk, however the game shows it, and how much. That goes into the stomach (fullness), is digested over some hours of
// the game's clock, and what the body doesn't use becomes weight in kilograms; what it lacks is taken off. The weight picks the stage,
// each with a margin: the way back is further than the way there. The game's own step at night is held while this is on.
// (0.73.50) What counts is the day's balance, not each minute's. Digested, a meal comes in faster than the body uses it, so each minute of it
// was over and went on at the gain rate, though the day as a whole was short: the user, "always gaining weight, and never losing it. Even in
// days that I burn a lot of calories". From the log: two energy drinks, 338 kcal, on a day she used 3739, were +0.75 kg within four of the
// game's hours. Now what was short (up to a day's use at rest) is paid back first, at the rate it came off, and only what is left over gains;
// the other way round, effort first takes off what a meal just put on, at the rate it went on. Tested outside the game on this code: eating
// what she uses, three meals a day for five days, was +11.6 kg, now -0.05; 870 kcal short a day for five days was +1.2 kg, now -4.3 (-4.35 by
// the rates); 930 over a day +20.0, now +13.6 (+15.5 by the rates, the last meal not yet digested); with Hold This Size nothing changes.

namespace kcal {
constexpr float kPoint = 25.f;            // kilocalories a point of the game's balance stands for (its 100: 2500)
constexpr float kGain = 1.f / 300.f, kLose = 1.f / 1000.f;  // kilograms a kilocalorie over, or short, is worth (much more than in life)
float g_digest = 300.f;                   // minutes of the game's clock 100 points take (Digestion Time; 0.73.96, was 720 since 0.32.1)
// (0.73.96) 720 let too little through to gain: calories reach the body only as the room empties. A Gold Leaf Burger (735 kcal) took 56 of
// her 105 points (Fullness per Bite 60), so 100 points in 12 hours were about 2600 kcal a day of such meals, against 1960 used at rest (93.5 kg),
// and nothing while full. The user: "the rate you lose weight is still faster than what you gain weight. My gain speed is 100%, while the lose
// speed is 50%". From the log: "4548 kcal in, 876 out ... +0.2" (the rest still in the stomach). In 5 hours it is about 6300 a day; a bigger
// stomach still takes longer (0.73.84).
// (0.73.84) at every size: the user, "the digestion takes the same time always. The negative of growing the capacity is that the player will
// have to spend more time full if they go overboard." Before, a full stomach took 720 minutes whatever it held.
constexpr float kOver = 0.70f;            // how much of the way to the next size has to be gone for it

// How much fits: more the heavier they are. (0.73.84) The user: "starts lower and scales with the weight stages. Chubby 1 gets 50 capacity
// and it grows along the way, so High 3 could have 100 and Max could have 130." A capacity in points, the same amount of food at every
// stage: 100 is what High 3 held before (1500 + 1500 * 10 / 13 of room). Straight between Low, Chubby 1, High 3 and Max (Weight and
// Measurements > Capacity at ...), by the stage the weight stands for (stageNow: between two stages it is between their capacities).
constexpr float kUnit = (1500.f + 1500.f * 10.f / 13.f) / 100.f;  // room a point of capacity is
float g_capAt[4] = {30.f, 50.f, 100.f, 130.f};                     // at Low, Chubby 1, High 3 and Max
constexpr int kCapStage[4] = {0, 4, 10, 13};
inline float capacity(float stage) {  // points
    const float s = std::isfinite(stage) ? std::max(0.f, std::min(float(kStages - 1), stage)) : 0.f;
    for (int i = 0; i < 3; ++i)
        if (s <= float(kCapStage[i + 1])) return g_capAt[i] + (g_capAt[i + 1] - g_capAt[i]) * (s - float(kCapStage[i])) / float(kCapStage[i + 1] - kCapStage[i]);
    return g_capAt[3];
}
inline float room(float stage) { return std::max(1.f, capacity(stage)) * kUnit; }
// What a day uses without any effort.
inline float need(float kg) { return 1200.f + 8.f * kg; }
// The stage a weight stands for, from the one it is at now. at(stage): the weight each is made for.
template <class At> int stageFor(float kg, int now, At at) {
    int s = now;
    while (s + 1 < kStages && kg > at(s) + kOver * (at(s + 1) - at(s))) ++s;
    while (s > 0 && kg < at(s) - kOver * (at(s) - at(s - 1))) --s;
    return s;
}
// What a full stomach adds to Belly Fat and Belly Roundness (1: 100 %), and how much of it shows: felt early.
constexpr float kFullFat = 0.35f, kFullRound = 0.45f;
inline float swell(float full) { return full <= 1.f ? std::pow(std::max(0.f, full), 0.8f) : std::min(2.4f, full); }  // (0.52.0: past the usual 100 a stretched stomach shows as much more)
struct Body { float energy = -1;  // (0.69.0) kilocalories still to digest; the stomach itself counts how full (-1: as full, an older save)
    float kg = -1, stomach = 0; int grown = 0, times = 0; bool was = false; float more = 1, pace = 1, rest = 1;
    float carry = 0; };  // (0.73.50) kilocalories over (+) or short (-) lately, already in the weight: at most a day's use at rest; not kept  // (rest: 0.62.0, a fitter body uses more)  // (more, pace: perks, 0.61.0)  // kilograms; kilocalories not digested yet; the stretching: tens over 100, times stuffed since the last ten, this time counted
// The stomach stretches (0.52.0). Full is 100 at first; stuffed is 20 over whatever full is. Stuffed so many times, and full is 10 more
constexpr float kStuffed = 0.20f;
inline float limit(const Body& b) { return (1.f + 0.1f * float(b.grown)) * b.more; }
inline float holds(const Body& b, float stage) { return room(stage) * limit(b); }
// After a meal: 0 nothing new, 1 stuffed once more, 2 and stretched with that. need: times (0: never), most: tens at most
inline int stretch(Body& b, float stage, int need, int most) {
    if (b.was || b.stomach < room(stage) * (limit(b) + kStuffed) - 1.f) return 0;
    b.was = true;
    if (need <= 0 || b.grown >= most) return 0;
    if (++b.times < need) return 1;
    b.times = 0, ++b.grown;
    return 2;
}
inline void settles(Body& b, float stage) { if (b.stomach < 0.7f * holds(b, stage)) b.was = false; }  // (counts again once it has emptied a good part)
// A meal: what fits goes in; the rest, past stuffed, doesn't count. (0.69.0) fill: how much room it takes, apart from its calories
// (a sandwich fills, a soda hardly). Returns the kilocalories that went in.
inline float eat(Body& b, float kc, float fill, float stage) {
    if (b.energy < 0) b.energy = b.stomach;
    const float in = std::max(0.f, std::min(fill, room(stage) * (limit(b) + kStuffed) - b.stomach)), share = fill > 0.01f ? in / fill : 1.f, kin = kc * share;
    b.stomach += in, b.energy += kin;
    return kin;
}
// Some minutes of the game's clock and the effort in them (kilocalories); returns what was used up.
inline float live(Body& b, float minutes, float effort, float stage, float gain, float lose) {
    (void)stage;  // (0.73.84: digestion no longer goes by the size)
    if (b.energy < 0) b.energy = b.stomach;
    const float got = std::min(b.stomach, 100.f * kUnit * b.pace * minutes / std::max(60.f, g_digest)), used = need(b.kg) * b.rest * minutes / 1440.f + effort;
    const float rel = b.stomach - got < 1.f ? b.energy : b.stomach > 0 ? b.energy * got / b.stomach : 0.f, over = rel - used;  // (the calories go with the room they took)
    b.stomach -= got, b.energy = std::max(0.f, b.energy - rel);
    if (!(gain > 0) && !(lose > 0)) return used;  // (Hold This Size: the weight stays, and nothing is owed)
    // (0.73.50) the day's balance: what goes the other way settles what is owed first, at the rate it was counted at
    { const float most = need(b.kg) * b.rest; b.carry = std::isfinite(b.carry) ? std::max(-most, std::min(most, b.carry)) : 0.f; }  // (at most a day's use at rest)
    float rest = over;
    if (rest > 0 && b.carry < 0) { const float back = std::min(rest, -b.carry); b.kg += back * kLose * lose, b.carry += back, rest -= back; }
    else if (rest < 0 && b.carry > 0) { const float back = std::min(-rest, b.carry); b.kg -= back * kGain * gain, b.carry -= back, rest += back; }
    b.kg += rest > 0 ? rest * kGain * gain : rest * kLose * lose;
    b.carry += rest;
    return used;
}
}  // namespace kcal

bool g_kcalOn = true;
int g_stretchAfter = 3, g_stretchMost = 100;  // (0.52.0) times stuffed for ten more; how much more at most
int g_gainPct = 100, g_losePct = 50, g_mealPct = 100, g_swellPct = 100;
int g_fillPct = 120;  // (0.71.14) Fullness per Bite: how much room food takes, its calories apart (the user: a stomach took far too many items)
// (0.73.50) The kilocalories in a stomach whose own weren't kept (a save slot from before 0.73.50): as much as food of no known kind brings for
// that room. Before, they were taken as the room itself: her save loaded with the stomach at 123 % of full (about 3200 of room) and that came in as
// 3200 kcal, 101.7 to 108.4 kg in the next game hours on 142 kcal eaten (the user: "It seems I'm always gaining weight, and never losing it").
float energyGuess(float stomach) { return std::max(0.f, stomach) / std::max(0.5f, 1.2f * float(g_fillPct) / 100.f); }
kcal::Body g_bodyOf[2];
int g_kgStage[2] = {-1, -1};            // the stage the weight was last matched to
float g_effortKcal[2] = {};             // not taken off yet
bool g_room = true, g_roomOk = true;    // the game's balance stops at 125: kept below that, so that it goes on telling what is eaten
float g_roomFrom = NAN;                 // what it was before it was last lowered
constexpr float kBalanceMost = 125.f, kRoomAt = 112.f, kRoomTo = 104.f;  // (104: the phone still says excess)
// (0.71.4) The game's own weight off: its balance kept in the middle, never an excess (100 and up) nor a shortfall, so the game neither
// warns of a gain or a loss nor steps the body at night. Each meal's rise is read first. Only with the scale on, and with Enabled.
bool g_noGame = true;
// (0.73.50) 40 to 60, back to 50 (was 60 to 90, back to 75): the user, "it sends notifications of weight gain everytime I eat something". From
// the log: a meal took it from 75 up to 95, five at a bite, before it was put back, close to the game's 100. Now a meal gets to about 65 at most.
constexpr float kKeepLow = 40.f, kKeepHigh = 60.f, kKeepTo = 50.f;
int g_useSeconds = 0;                   // how long something has been eaten, drunk or used, at the limit
float g_balance = NAN;                  // the game's, as last read
uintptr_t g_balanceRec = 0;
int g_balanceWho = -1, g_lastMinute = -1;
double g_mealAt = 0;
float g_mealIn = 0, g_mealPts = 0, g_mealLost = 0;

// What each stage weighs: the game's own number at its Max, the shape's at ours, evenly between; 4 kg a step below.
float stageKg(int w, int s) {
    const float base = (w == JASON ? 215.f : 134.f) * 0.45359f, set = g_body[w].s.weight * 0.45359f;
    const float top = set > base + 20.f ? set : base + (w == JASON ? 75.f : 60.f);
    return s <= kVanillaMax ? base - 4.f * float(kVanillaMax - s) : base + (top - base) * partOf(s);
}
float kgOf(int w) { return g_kcalOn ? g_bodyOf[w].kg : -1.f; }
// (0.73.0) For Getting Used to It: the stage, and how far the scale is between it and the next one up or down (at most half a stage either way).
float stageNow(int w) {
    if (w != JASON && w != LUCIA) return -1.f;
    const int s = stageOf(w);
    if (s < 0) return -1.f;
    const float kg = kgOf(w), at = stageKg(w, s);
    if (!(kg > 0)) return float(s);
    float f = 0;
    if (kg >= at && s + 1 < kStages) { const float up = stageKg(w, s + 1); if (up > at + 0.1f) f = (kg - at) / (up - at); }
    else if (kg < at && s > 0) { const float down = stageKg(w, s - 1); if (at > down + 0.1f) f = (kg - at) / (at - down); }
    return float(s) + (std::isfinite(f) ? std::max(-0.5f, std::min(0.5f, f)) : 0.f);
}
float fullLimit(int w) { return kcal::limit(g_bodyOf[w]); }
float fullness(int w) { return g_bodyOf[w].stomach / kcal::holds(g_bodyOf[w], stageNow(w)); }  // 1: full, whatever full is by now
// (0.73.84) In points of capacity: what is in the stomach, full, and stuffed
float fullPts(int w) { return g_bodyOf[w].stomach / kcal::kUnit; }
float fullMost(int w) { return kcal::holds(g_bodyOf[w], stageNow(w)) / kcal::kUnit; }
float stuffedPts(int w) { return kcal::room(stageNow(w)) * (kcal::limit(g_bodyOf[w]) + kcal::kStuffed) / kcal::kUnit; }
void matchKg(int w) {  // the stage was set by something else (a load, the menu, the first time): the weight goes with it
    const int s = stageOf(w);
    if (s < 0 || (s == g_kgStage[w] && g_bodyOf[w].kg > 0)) return;
    const bool keepIt = g_bodyOf[w].kg > 0 && kcal::stageFor(g_bodyOf[w].kg, s, [&](int i) { return stageKg(w, i); }) == s;
    if (!keepIt) g_bodyOf[w].kg = stageKg(w, s);
    g_kgStage[w] = s, g_lifeDirty = true;
}
void toStage(int w) {  // the weight may have gone over to another size
    const int s = stageOf(w);
    if (s < 0) return;
    g_bodyOf[w].kg = std::max(stageKg(w, 0) - 2.f, std::min(stageKg(w, kStages - 1) + 5.f, g_bodyOf[w].kg));
    const int to = kcal::stageFor(g_bodyOf[w].kg, s, [&](int i) { return stageKg(w, i); });
    if (to == s) return;
    if (g_scene && !g_sceneBlack) { g_stageDue[w] = true; return; }  // not in view of a scene: the body and clothes are made anew
    g_st[w].extra = to - g_st[w].vanilla, g_dirty = true, g_kgStage[w] = to;
    logf("weight: %s at %.1f kg: %s -> %s", whoName(w), g_bodyOf[w].kg, kStageName[s], kStageName[to]);
    if (to > kVanillaMax) tips::due(tips::BELLY);  // (0.73.5)
    if (fx::on(fx::NOTICES)) fitnessf(to > s ? "Heavier Build" : "Lighter Build", float(to) / float(kStages - 1), fitbox::BUILD, "%s is %s now, at %.1f %s.", whoName(w), kStageName[to], wtv(g_bodyOf[w].kg), wtu());  // (0.73.82) the ring: the stage, of all of them
}
// (0.69.0) How much room a food takes, from its calories as the game's table has them and its kind: meat, bread and fish fill most,
// fruit and juice well, fried and salty about as much as their calories, sweets less; fizzy drinks and alcohol take less (the bubbles go)
// coffee and tea little. Never less than a small glass of water.
float fillOf(float kc, uint16_t taste) {
    using namespace fx;
    float by = 1.f;
    if (taste & (MEAT | BAKED | SEAFOOD)) by = 2.0f;
    else if (taste & FRESH) by = 1.6f;
    else if (taste & FRIED) by = 1.3f;
    else if (taste & SALTY) by = 1.1f;
    else if (taste & SWEET) by = 0.8f;
    if (taste & (FIZZY | BOOZE)) by *= 0.7f;
    float f = kc * by;
    if ((taste & COFFEE) && !(taste & (MEAT | BAKED))) f = 60.f + 0.6f * kc;
    return std::max(80.f, f);
}
void ate(int w, float kc, float pts, float fill = -1.f) {
    const int s = stageOf(w);
    const float sf = stageNow(w);  // (0.73.84) the capacity goes by the weight
    const float before = fullness(w), in = kcal::eat(g_bodyOf[w], kc, (fill >= 0 ? fill : 1.2f * kc) * float(g_fillPct) / 100.f, sf);
    g_today[w].eaten += in;
    g_mealIn += in, g_mealPts += pts, g_mealLost += kc - in, g_mealAt = g_now;
    if (before < 0.85f && fullness(w) >= 0.85f && g_now >= fx::g_run.comaUntil) fx::startComa(s, "a full stomach");
    if (const int did = kcal::stretch(g_bodyOf[w], sf, g_stretchAfter, g_stretchMost / 10)) {
        const kcal::Body& b = g_bodyOf[w];
        logf("weight: %s is stuffed (%d of %d)%s: full is %.0f, stuffed %.0f", whoName(w), did == 2 ? g_stretchAfter : b.times, g_stretchAfter, did == 2 ? ", the stomach has stretched" : "", fullMost(w), stuffedPts(w));
        tips::due(tips::STUFFED);  // (0.73.5)
        if (fx::on(fx::NOTICES)) {
            if (did == 2) newsf(news::TOAST, "Living Large: %s's stomach has stretched: full is %.0f now", whoName(w), fullMost(w));
            else newsf(news::TOAST, "Living Large: %s is stuffed (%d of %d until the stomach stretches)", whoName(w), b.times, g_stretchAfter);
        }
    }
    g_lifeDirty = true;
}
// What is owed by the food in their hands (0.60.0): the first bite the game counts gives all of the item's calories, over some seconds.
float g_owe = 0, g_owePart = 0, g_oweFill = 0;  // (fill: 0.69.0, the room it takes, owed alongside)
int g_oweWho = -1, g_biteRun = -1;
double g_biteAt = -100;
bool g_plain = false;                   // nothing in it (water)
void bite(int w, float pts) {
    const fx::FoodRow* r = fx::food::g_byItem && g_now - fx::food::g_itemAt < 10.0 ? fx::food::row(fx::food::g_item) : nullptr;
    if (!r) return ate(w, pts * kcal::kPoint * fx::food::kTableBy * g_mealPct / 100.f, pts, pts * kcal::kPoint * g_mealPct / 100.f);
    // (0.71.1) the same item eaten again: the game never empties the hands in between, so it is the same run. The inventory tells
    // (one fewer: another one, food.inc); where it can't be read, a pause of over 3.5 s between bites does (one item's: 1-2.4 s apart).
    // (0.71.3) And by the bites: the game's points since this one was counted reach one whole item's (learned): the next is another.
    namespace fd = fx::food;
    static float since = 0;  // the game's points since the item was counted
    static int counted = 0;  // items counted in this run
    static uint32_t runItem = 0;
    static int runHands = 0;  // (0.73.58) the most held in this run, taken at its bites: g_handsMost is the next run's by its first bite
    const bool run = g_biteRun == fd::g_itemRun && g_now - g_biteAt < 25.0;
    if (!run && counted == 1 && runHands <= 1 && since > 0) fd::learnPts(runItem, since, "eaten alone");  // the run before: one item, whole
    runHands = run ? std::max(runHands, fd::g_handsMost) : fd::g_handsMost;
    const float one = fd::ptsOf(fd::g_item);
    const bool full = run && pts > 0 && one > 0 && since >= one - 0.1f;
    const bool hand = run && fd::g_next;
    if (hand && since > 0) fd::learnPts(fd::g_item, since, "one hand done");
    const bool same = run && !hand && !full;
    if (run && !same) {
        static int told = 0;
        if (told++ < 60) logf("food: another %08X: %s (%.2f points since the last one counted)", fd::g_item, hand ? "one hand done" : "a whole one's points eaten", since);
    }
    g_biteRun = fd::g_itemRun, g_biteAt = g_now, fd::g_next = false;
    if (same) { since += pts; return; }
    since = pts, counted = run ? counted + 1 : 1, runItem = fd::g_item;
    const float kc = fx::food::kcal(*r) * g_mealPct / 100.f, fill = fillOf(float(r->kcal), r->taste) * g_mealPct / 100.f;  // (fill: from the table's own number)
    if (g_oweWho != w) g_owe = 0, g_oweFill = 0;
    g_owe += kc, g_oweFill += fill, g_owePart = std::max(20.f, g_owe / 5.f), g_oweWho = w, g_plain = kc < 1.f;
    {   // (0.72.0) a drink: cools them and ends the thirst of a long soak (seams.inc)
        const char* nm = r->name ? r->name : "";
        const bool drink = (r->taste & (fx::FIZZY | fx::BOOZE | fx::COFFEE)) || kc < 1.f;
        bool named = false;
        for (const char* w : {"Juice", "Water", "Smoothie", "Drink", "Tea", "Shake", "Soda", "Lemonade", "Milk"}) named = named || strstr(nm, w);
        if (drink || named) fx::g_drankAt = g_now;
    }
    static int told = 0;
    if (told++ < 80) logf("food: %s: %.0f kcal, room %.0f (the game: %.1f points for the first bite)", r->name, kc, fill, pts);
}
void oweTick(int w) {  // once a second
    if (g_plain) g_plain = false, ate(w, 0.f, 0.01f, 100.f), g_oweFill = 0;  // (water fills a little)
    if (float& free = fx::perk::g_free[fx::moodWho(w)]; free > 0) {  // (0.61.0) on the house
        if (g_oweWho != w) g_owe = 0, g_oweFill = 0;
        g_owe += free * g_mealPct / 100.f, g_oweFill += 1.4f * free * g_mealPct / 100.f, g_owePart = std::max(20.f, g_owe / 5.f), g_oweWho = w, free = 0;
    }
    if (g_owe <= 0 || g_oweWho != w) return;
    const float now = std::min(g_owe, g_owePart), fillNow = g_owe > 0 ? g_oweFill * now / g_owe : 0.f;
    g_owe -= now, g_oweFill = std::max(0.f, g_oweFill - fillNow);
    ate(w, now, 0.01f, fillNow);
}
void readBalance(int w) {
    uint32_t f[6];
    if (!g_rec[w].S || !recOk(w, f)) { g_balance = NAN; return; }
    float b = 0;
    memcpy(&b, &f[4], 4);
    if (!std::isfinite(b) || std::fabs(b) > 5000.f) { g_balance = NAN; return; }
    const bool inHand = TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(PLAYER::PLAYER_PED_ID(), FALSE) != FALSE;
    static double usedAt = -100;
    if (inHand) usedAt = g_now;
    const bool same = g_balanceRec == g_rec[w].S && g_balanceWho == w && std::isfinite(g_balance) && g_now >= g_quietUntil;
    if (same && b != g_balance) {
        static int told = 0;
        static float said = 1e9f;
        if (std::fabs(b - said) >= 1.f && told < 120) ++told, said = b, logf("weight: the game's calorie balance %.1f -> %.1f", g_balance, b);
        // (only with nothing eaten just now: a bite can come to the same number)
        if (std::isfinite(g_roomFrom) && g_now - usedAt > 5.0 && b - g_balance > 6.f && std::fabs(b - g_roomFrom) < 0.01f) {
            g_roomOk = false;
            logf("weight: the game put its balance back to %.1f: left alone from now on, meals past its limit go by time", b);
        } else if (b > g_balance && b - g_balance < 400.f) bite(w, b - g_balance);
    }
    const bool keep = g_noGame && g_roomOk && (b > kKeepHigh || b < kKeepLow) && b <= kBalanceMost + 0.5f && g_now >= g_quietUntil;
    if (keep || (g_room && g_roomOk && b > kRoomAt && b <= kBalanceMost + 0.5f && g_now >= g_quietUntil)) {
        uint32_t put = 0;
        const float to = keep ? kKeepTo : kRoomTo;
        memcpy(&put, &to, 4);
        if (recPut(g_rec[w].S + 16, put)) {
            static int told = 0;
            if (told < 20) ++told, logf(keep ? "weight: the game's balance %.1f -> %.0f, kept in the middle (its own weight off; limit %.0f)" : "weight: the game's balance %.1f -> %.0f, below its limit of %.0f", b, to, kBalanceMost);
            g_roomFrom = b, b = to;
        } else g_roomOk = false;
    }
    g_balance = b, g_balanceRec = g_rec[w].S, g_balanceWho = w;
    // at the limit and not to be lowered: what is in their hands counts by time (it may be no food)
    const bool uses = g_room && b >= kBalanceMost - 0.5f && inHand;
    g_useSeconds = uses ? g_useSeconds + 1 : 0;
    if (uses && fx::food::g_next && g_useSeconds > 5) g_useSeconds = 1;  // (0.71.1) another one of the same: counted again
    if (uses && fx::food::g_byItem && fx::food::row(fx::food::g_item)) { if (g_useSeconds == 5) bite(w, 0.f); }
    else if (uses && g_useSeconds > 4 && g_useSeconds <= 24) ate(w, 30.f * g_mealPct / 100.f, 1.2f);
}
void kcalTick(int who) {  // once a second
    for (int w = 0; w < 2; ++w) matchKg(w);
    // (0.73.52) the weight the day starts from: at midnight, or once a save has loaded and settled
    if (g_kcalOn && g_now >= g_quietUntil) for (int w = 0; w < 2; ++w) if (g_today[w].kgStart <= 0 && g_bodyOf[w].kg > 0) g_today[w].kgStart = g_bodyOf[w].kg, g_lifeDirty = true;
    for (int w = 0; w < 2; ++w) g_kgShown[w].store(g_kcalOn && g_bodyOf[w].kg > 0 ? g_bodyOf[w].kg : 0.f, std::memory_order_relaxed);
    const int h = CLOCK::GET_CLOCK_HOURS(), m = CLOCK::GET_CLOCK_MINUTES();
    const int now = h >= 0 && h < 24 && m >= 0 && m < 60 ? h * 60 + m : -1;
    int gone = now >= 0 && g_lastMinute >= 0 && g_now >= g_quietUntil ? (now - g_lastMinute + 1440) % 1440 : 0;
    // (0.73.96) the clock's minutes the scale lets go, and why: a game day of 7 minutes of play counted 876 kcal used (about 10 of its 24
    // hours), so some time is not lived. Logged to find out where it goes (a sleep, a load, no character).
    static int dropTold = 0;
    const int seen = now >= 0 && g_lastMinute >= 0 ? (now - g_lastMinute + 1440) % 1440 : 0;
    const char* drop = seen < 2 ? nullptr : g_now < g_quietUntil ? "just after a load" : gone > 1200 ? "a jump of over 20 hours" : !g_kcalOn ? nullptr : who < 0 ? "no character" : stageOf(who) < 0 ? "no stage yet" : nullptr;
    if (drop && dropTold < 60) ++dropTold, logf("weight: %d minutes of the clock (%02d:%02d to %02d:%02d) not counted: %s", seen, g_lastMinute / 60, g_lastMinute % 60, now / 60, now % 60, drop);
    else if (seen >= 30 && !drop && dropTold < 60) ++dropTold, logf("weight: %d minutes of the clock at once (%02d:%02d to %02d:%02d), counted", seen, g_lastMinute / 60, g_lastMinute % 60, now / 60, now % 60);
    if (gone > 1200) gone = 0;  // the clock put back a little, not a day slept
    g_lastMinute = now;
    if (!g_kcalOn || who < 0 || stageOf(who) < 0) { g_effortKcal[0] = g_effortKcal[1] = 0; g_balance = NAN; return; }
    readBalance(who);
    oweTick(who);
    kcal::Body& b = g_bodyOf[who];
    for (int w = 0; w < 2; ++w) g_bodyOf[w].more = fx::perk::roomBy(fx::moodWho(w)), g_bodyOf[w].pace = fx::perk::hungerBy(fx::moodWho(w)) * workHunger(w), g_bodyOf[w].rest = restBy(w);
    const float diet = fx::Mood::starved(fx::g_kept[fx::moodWho(who)]);  // (a crash diet: off slower, back faster)
    const float held = g_hold ? 0.f : 1.f;  // (0.62.0) Hold This Size: digested and used, but the weight stays
    const float used = kcal::live(b, float(gone), g_effortKcal[who], stageNow(who), held * g_gainPct / 100.f * (1.f + 0.5f * diet), held * g_losePct / 100.f * (1.f - 0.4f * diet));
    fx::Mood::lived(fx::g_kept[fx::moodWho(who)], used, fullness(who));  // (0.73.1: by the stomach too: something in it pays the deficit back)
    g_effortKcal[who] = 0, g_today[who].used += used;
    if (used > 0) g_lifeDirty = true;
    kcal::settles(b, stageNow(who));
    toStage(who);
    if (g_mealPts > 0 && g_now - g_mealAt > 3.0) {
        const fx::FoodRow* what = fx::food::g_byItem && g_now - fx::food::g_itemAt < 20.0 ? fx::food::row(fx::food::g_item) : nullptr;
        logf("weight: %s ate %.0f kcal (%.1f of the game's balance%s): %.0f of %.0f full, %.1f kg", whoName(who), g_mealIn, g_mealPts,
             g_mealLost > 1 ? ", more than fits" : "", fullPts(who), fullMost(who), b.kg);
        if (fx::on(fx::NOTICES)) {
            if (g_mealLost > 1) newsf(news::TOAST, "Living Large: %s is too full: the rest doesn't count", whoName(who));
            else newsf(news::TOAST, "Living Large: %s%s+%.0f kcal, %.0f of %.0f full", what ? what->name : "", what ? ", " : "", g_mealIn, fullPts(who), fullMost(who));
        }
        fx::fed(who, g_mealIn);
        g_mealIn = g_mealPts = g_mealLost = 0;
    }
}
void gradualTick() {  // the body between two sizes, by the scale: half a percent of the way to Max at a time. Never in view of a scene
    if (g_scene && !g_sceneBlack) return;
    for (int w = 0; w < 2; ++w) {
        const int s = stageOf(w);
        const float lo = stageKg(w, kVanillaMax), hi = stageKg(w, kStages - 1), kg = g_bodyOf[w].kg;
        const bool is = g_gradual && g_kcalOn && s > kVanillaMax && kg > 0 && g_kgStage[w] == s;
        const float to = is ? std::min(1.f, std::max(0.02f, (kg - lo) / (hi - lo))) : -1.f, now = g_partNow[w].load(std::memory_order_relaxed);
        if (!is ? now >= 0 : now < 0 || std::fabs(to - now) > 0.004f) g_partNow[w].store(is ? std::round(to * 200.f) / 200.f : -1.f, std::memory_order_relaxed);
    }
}
void swellTick() {  // every tick: the belly grows with the stomach, over some seconds, by its Belly Fat and Belly Roundness
    static double last = 0;
    static float now[2] = {};
    const float dt = float(std::min(0.2, std::max(0.0, g_now - last)));
    last = g_now;
    for (int w = 0; w < 2; ++w) {
        const float to = g_kcalOn && g_profile != 2 && stageOf(w) > kVanillaMax ? kcal::swell(fullness(w) * fullLimit(w)) * g_swellPct / 100.f : 0.f;
        now[w] += (to - now[w]) * (1.f - std::exp(-dt / 3.f));
        const float step = std::round(now[w] * 200.f) / 200.f;  // (half a percent at a time: not new values every tick)
        g_fullFat[w].store(kcal::kFullFat * step, std::memory_order_relaxed), g_fullRound[w].store(kcal::kFullRound * step, std::memory_order_relaxed);
    }
}

// ---- its page ---------------------------------------------------------------------------------------------------------
int pageWho();
void txtKg(void*, char* o, uint32_t n) {
    const int w = pageWho(), s = stageOf(w);
    if (s < 0 || g_bodyOf[w].kg <= 0) return (void)snprintf(o, n, "not known yet");
    snprintf(o, n, "%s: %.1f %s, %s", whoName(w), wtv(g_bodyOf[w].kg), wtu(), kStageName[s]);
}
void txtNext(void*, char* o, uint32_t n) {
    const int w = pageWho(), s = stageOf(w);
    if (s < 0) return (void)snprintf(o, n, "-");
    char down[64] = "smallest", up[64] = "largest";
    if (s > 0) snprintf(down, sizeof down, "%s below %.1f %s", kStageName[s - 1], wtv(stageKg(w, s) - kcal::kOver * (stageKg(w, s) - stageKg(w, s - 1))), wtu());
    if (s + 1 < kStages) snprintf(up, sizeof up, "%s above %.1f %s", kStageName[s + 1], wtv(stageKg(w, s) + kcal::kOver * (stageKg(w, s + 1) - stageKg(w, s))), wtu());
    snprintf(o, n, "%s; %s", down, up);
}
void txtFull(void*, char* o, uint32_t n) {
    const int w = pageWho();
    snprintf(o, n, "%.0f of %.0f, stuffed at %.0f (%.0f kcal to digest)", fullPts(w), fullMost(w), stuffedPts(w), g_bodyOf[w].energy < 0 ? g_bodyOf[w].stomach : g_bodyOf[w].energy);
}
void txtStretch(void*, char* o, uint32_t n) {
    const kcal::Body& b = g_bodyOf[pageWho()];
    if (g_stretchAfter <= 0) return (void)snprintf(o, n, "+%d%%, off", b.grown * 10);  // (0.73.84: a share of the capacity, as before)
    if (b.grown >= g_stretchMost / 10) return (void)snprintf(o, n, "+%d%%, as far as it goes", b.grown * 10);
    snprintf(o, n, "+%d%%, stuffed %d of %d times%s", b.grown * 10, b.times, g_stretchAfter, b.was ? " (counts again once emptier)" : "");
}
void txtKcal(void*, char* o, uint32_t n) {
    const Today& t = g_today[pageWho()];
    snprintf(o, n, "eaten %.0f, used %.0f: %+.0f kcal", t.eaten, t.used, t.eaten - t.used);
}
void txtGame(void*, char* o, uint32_t n) {
    if (std::isfinite(g_balance)) snprintf(o, n, "%.0f of %.0f at most", g_balance, kBalanceMost);
    else snprintf(o, n, g_kcalOn ? "the game's record isn't found yet: meals can't be seen" : "off");
}
void moreKg(float kg) {
    const int w = pageWho();
    if (!g_kcalOn) return notifyf("Living Large: Calories and Weight is off");
    matchKg(w);
    if (g_bodyOf[w].kg <= 0) return;
    g_bodyOf[w].kg += kg, g_lifeDirty = true;
    toStage(w);
}
int pct300(int32_t v) { return std::max(0, std::min(300, v)); }
void makeScale(void* c, KeroMenu main) {
    const KeroMenu page = g_api->menu_create(c, "Living Large Scale");
    g_api->add_link(c, main, "Calories and Weight", "The scale in kilograms, calories, and how full they are.", page);
    g_api->add_info(c, page, "Weight", "The scale. The size follows it.", txtKg, nullptr);
    measureRows(c, page);
    g_api->add_info(c, page, "Next Sizes", "The way back is further than the way there, so a size doesn't come and go.", txtNext, nullptr);
    g_api->add_info(c, page, "Fullness", "In points: the capacity grows with the weight (the Capacity rows). 100 points digest in Digestion Time (5 hours of the game's clock at first: 10 minutes of play) at every size, so a bigger, fuller stomach stays full longer. What doesn't fit doesn't count.", txtFull, nullptr);
    g_api->add_info(c, page, "Stretched", "Stuffed is a fifth over full. Each time they get there counts once, and again only after the stomach has emptied to about two thirds. Often enough, and full is a tenth more.", txtStretch, nullptr);
    g_api->add_info(c, page, "Today", "Eaten and used since midnight. Being alive, moving and training use calories; more the heavier.", txtKcal, nullptr);
    g_api->add_info(c, page, "Game's Balance", "The calorie balance of the phone's Fitness app, where the mod sees meals.", txtGame, nullptr);
    std::vector<KeroItem> saved;
    saved.push_back(g_api->add_toggle(c, page, "Calories and Weight", "On: what they eat and do changes their weight and size as the day goes on. Off: one stage a night at most, by the game's rule, as before 0.32.",
                                      g_kcalOn ? 1 : 0, [](void*, int32_t v) { g_kcalOn = v != 0; }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Gain Speed", "Percent. 100: 300 kcal more than the day uses are 1 kg. 0: no gain.", g_gainPct, 0, 300, 10, "%d%%", [](void*, int32_t v) { g_gainPct = pct300(v); }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Loss Speed", "Percent. 100: 1000 kcal fewer than the day uses are 1 kg. 0: no loss. A meal first pays back what the day was short, at this rate.", g_losePct, 0, 300, 10, "%d%%", [](void*, int32_t v) { g_losePct = pct300(v); }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Digestion Time", "Hours of the game's clock 100 points of fullness take to digest; the calories reach the body as it empties. "
                                   "Shorter: hungry again sooner, more eaten in a day, so more to gain. 12: as before 0.73.96. Needs Calories and Weight on.", int(kcal::g_digest / 60.f + 0.5f), 1, 24, 1, "%d h",
                                   [](void*, int32_t v) { kcal::g_digest = 60.f * float(std::max(1, std::min(24, int(v)))); }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Fullness per Bite", "Percent. How much each bite fills the stomach; its calories stay the same. 100: as before 0.71.14 (filling up took many items, "
                                   "and all their calories). 200: full on half as many, with half the calories. Needs Calories and Weight on.", g_fillPct, 50, 400, 10, "%d%%",
                                   [](void*, int32_t v) { g_fillPct = std::max(50, std::min(400, int(v))); }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Meal Size", "Percent. How many calories food and drink have (how much they fill: Fullness per Bite).", g_mealPct, 0, 300, 10, "%d%%", [](void*, int32_t v) { g_mealPct = pct300(v); }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Full Belly", "Percent. From Chubby 1 a full stomach adds to Belly Fat and Belly Roundness (100: 35 and 45 at 100, more past it) and it goes back as it empties. 0: off.", g_swellPct, 0, 300, 10, "%d%%", [](void*, int32_t v) { g_swellPct = pct300(v); }, nullptr));
    {   // (0.73.84) the capacity at four stages, straight between them
        static const char* const kName[4] = {"Capacity at Low", "Capacity at Chubby 1", "Capacity at High 3", "Capacity at Max"};
        static const char* const kDesc[4] = {"Points the stomach holds at Low. Between two of these rows it grows with the weight.", "Points the stomach holds at Chubby 1.",
                                             "Points the stomach holds at High 3. 100: what every size held before 0.73.84.", "Points the stomach holds at Max."};
        for (int k = 0; k < 4; ++k)
            saved.push_back(g_api->add_int(c, page, kName[k], kDesc[k], int(kcal::g_capAt[k]), 10, 300, 5, "%d", [](void* u, int32_t v) { kcal::g_capAt[reinterpret_cast<intptr_t>(u)] = float(std::max(10, std::min(300, int(v)))); }, reinterpret_cast<void*>(intptr_t(k))));
    }
    saved.push_back(g_api->add_int(c, page, "Stretches After", "How often they have to be stuffed until the stomach holds a tenth more. 0: it never stretches.", g_stretchAfter, 0, 20, 1, "%d times", [](void*, int32_t v) { g_stretchAfter = std::max(0, std::min(20, v)); }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Most Stretch", "How far over the capacity it may go, in percent. The most Full Belly adds to Belly Fat and Belly Roundness grows with it.", g_stretchMost, 0, 100, 10, "+%d%%", [](void*, int32_t v) { g_stretchMost = std::max(0, std::min(100, v)); }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Count Every Meal", "The game's calorie balance stops at 125 and shows no more meals then. On: it is kept a little lower (104, still an excess for the game), so every meal counts. Off: the balance is left alone.",
                                      g_room ? 1 : 0, [](void*, int32_t v) { g_room = v != 0; }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Game's Own Weight Off", "On: only the mod's weight counts. The game's calorie balance is kept in the middle (40 to 60 of its 100, back to 50), so the game never warns of a gain or a loss, nor changes the body at night; every meal is still counted. Off: the game's balance is left to it (with Count Every Meal as set).",
                                      g_noGame ? 1 : 0, [](void*, int32_t v) { g_noGame = v != 0; }, nullptr));
    g_api->add_header(c, page, "Try It");
    g_api->add_action(c, page, "Gain 1 kg", "1 kg more on the scale at once; the size follows once a stage's weight is passed. Needs Calories and Weight on.", [](void*) { moreKg(1.f); }, nullptr);
    g_api->add_action(c, page, "Lose 1 kg", "1 kg off the scale at once; the size follows once a stage's weight is passed. Needs Calories and Weight on.", [](void*) { moreKg(-1.f); }, nullptr);
    g_api->add_action(c, page, "Empty Stomach", "Nothing left in the stomach or to digest, at once; the weight stays. Needs Calories and Weight on.", [](void*) { if (!g_kcalOn) return notifyf("Living Large: Calories and Weight is off"); g_bodyOf[pageWho()].stomach = 0, g_bodyOf[pageWho()].energy = 0, g_lifeDirty = true; }, nullptr);
    g_api->add_action(c, page, "Unstretch the Stomach", "The stomach back to its first size (Stretched: +0), and the times stuffed count from 0 again. Needs Calories and Weight on.", [](void*) { if (!g_kcalOn) return notifyf("Living Large: Calories and Weight is off"); kcal::Body& b = g_bodyOf[pageWho()]; b.grown = b.times = 0, b.was = false, b.stomach = std::min(b.stomach, kcal::room(stageNow(pageWho())) * (1.f + kcal::kStuffed)), g_lifeDirty = true; }, nullptr);
    for (KeroItem i : saved) g_api->item_set_saved(c, i, 1);
}
