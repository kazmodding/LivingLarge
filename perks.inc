// Living Large: perks (0.61.0), inside namespace fx, after shops.inc. The rules: research/city-and-food/SHOPS-AND-PERKS.md.
// Each character has their own. Only arithmetic and what the rest of the mod already counts; the game is asked nothing here but where the player stands.
//   P1 Regular's Discount   shops.inc (Regulars)
//   P2 On the House         every 5th visit at a place known for 30 visits: a second portion, wanted or not
//   P3 Big Eater            90% full on 5 of 7 days: more room, a shorter food coma; hungry sooner, more cravings
//   P4 Comfort Food         the favourite while low: twice the lift, half as much each time again that day
//   P5 Sugar Rush           sweet or fizzy: breath back faster for a minute, then a slump
//   P6 Hearty Meal          a good meal of meat, not stuffed: less damage for two game hours, a little slower
//   P7 Light Eater          a whole day of fresh food: conditioning faster, more cravings
//   P8 Known Around Here    heavy, happy and known at three places: kind words there, more jokes elsewhere
namespace perk {
bool g_on = true;
struct State {
    int day = -1;                                    // the game day the tallies are for
    uint8_t fullDays = 0, emptyRun = 0;              // P3: bit 0 yesterday, bit 6 a week ago: 90 % full; days in a row under 60 %
    float dayFull = 0, dayMood = 0;                  // the most of today
    bool big = false, light = false, known = false;  // P3, P7, P8
    int comfortDay = -1, comforts = 0;               // P4
    uint32_t comfortFav = 0;
    double rushUntil = -1, slumpUntil = -1, nextRush = -1;  // P5 (seconds)
    bool slumpTwice = false;
    int heartyUntil = -1, heartyAt = -100000;        // P6 (minutes of the game's clock, all days counted)
    int fresh = 0; bool junk = false; float kc = 0;  // P7: today
    const char* lost[8] = {};                        // why the last one went, for the menu
};
State g_s[2];         // by moodWho: Jason 0, Lucia 1
int g_i = 1;          // the one played now
int g_minute = 0;     // the game's clock: day * 1440 + minutes
float g_full[2] = {};
float g_free[2] = {}; // P2: kilocalories still to come
bool g_nearKnown = false, g_dirty = false;
State& now() { return g_s[g_i]; }
int bits(uint8_t b) { int n = 0; for (; b; b &= b - 1) ++n; return n; }
bool junkOf(uint16_t t) { return (t & (FRIED | FIZZY)) || ((t & SWEET) && !(t & FRESH)); }  // (fruit and juice are fresh)

// ---- what they give, asked by the rest of the mod
float roomBy(int i) { return g_on && g_s[i].big ? 1.2f : 1.f; }        // P3: a fifth more before stuffed
float hungerBy(int i) { return g_on && g_s[i].big ? 1.25f : 1.f; }     // P3: digested sooner
float comaBy() { return g_on && now().big ? 0.67f : 1.f; }            // P3: a third shorter (later, as there is more room)
float craveBy(int i) { return g_on ? 1.f + (g_s[i].big ? 0.25f : 0.f) + (g_s[i].light ? 0.33f : 0.f) : 1.f; }  // P3, P7
float condBy(int i) { return g_on && g_s[i].light ? 1.25f : 1.f; }     // P7
bool hearty(const State& s) { return s.heartyUntil > g_minute; }
float resist() { return g_on && hearty(now()) ? 0.10f : 0.f; }        // P6
float rateBy() { return g_on && hearty(now()) ? 0.95f : 1.f; }        // P6
float breathBy(double t) { const State& s = now(); return !g_on ? 1.f : t < s.rushUntil ? 1.5f : t < s.slumpUntil ? 0.75f : 1.f; }  // P5
float jokesBy() { return !g_on || !now().known ? 1.f : g_nearKnown ? 0.f : 1.25f; }  // P8
float kindBy() { return g_on && now().known && g_nearKnown ? 2.f : 1.f; }

// ---- a meal
// P4, before it counts: by how much its lift is taken. favTimes: how often the favourite has been had
float comfort(int i, bool isFav, float mood, uint32_t fav, int favTimes) {
    State& s = g_s[i];
    if (!g_on || !fav) return 1.f;
    if (fav != s.comfortFav) {
        if (s.comfortFav) s.lost[3] = "a new favourite: after eating it three times";
        s.comfortFav = fav, g_dirty = true;
    }
    if (!isFav || mood >= 40.f || favTimes < 3) return 1.f;
    if (s.comfortDay != s.day) s.comfortDay = s.day, s.comforts = 0;
    if (s.comforts >= 3) return 1.f;
    const float by = 2.f / float(1 << s.comforts);  // 2, 1, a half
    if (++s.comforts == 3) s.lost[3] = "three times today: again tomorrow";
    g_dirty = true;
    return by;
}
// after it: what it was, how much, how full now. Returns a line for the screen, or nothing
const char* ate(int i, uint16_t taste, float kc, float full, bool winded, double t) {
    State& s = g_s[i];
    const char* say = nullptr;
    if (!g_on) return say;
    // P5
    if ((taste & (SWEET | FIZZY)) && kc >= 150.f) {
        if (t < s.rushUntil) {
        } else if (t < s.slumpUntil) s.slumpUntil = t, s.nextRush = t + 300.0, s.slumpTwice = true, say = "the sugar shakes off the slump, but the next one will be worse";
        else if (t >= s.nextRush) {
            s.rushUntil = t + 60.0, s.slumpUntil = s.rushUntil + (s.slumpTwice ? 180.0 : 90.0), s.nextRush = s.slumpUntil + 300.0, s.slumpTwice = false;
            say = "a sugar rush: breath comes back faster for a minute";
        }
    }
    // P6
    if ((taste & MEAT) && kc >= 600.f && full >= 0.6f && full <= 0.95f && !winded && g_minute - s.heartyAt >= 360) {
        s.heartyUntil = g_minute + 120, s.heartyAt = g_minute, g_dirty = true;
        say = "a hearty meal: harder to hurt for two hours, a little slower";
    }
    // P7
    if (taste & FRESH) ++s.fresh;
    s.kc += kc;
    if (junkOf(taste) && !s.junk) {
        s.junk = true;
        if (s.light) s.light = false, s.lost[6] = "something fried, sweet or fizzy", say = "that was the end of eating light", g_dirty = true;
    }
    return say;
}
// P2, from shops.inc: a visit counted. Returns the kilocalories given, 0 none
float onTheHouse(int i, int step, int visits, float kc) {
    if (!g_on || step < 3 || visits % 5 || g_full[i] > 0.85f || kc <= 0) return 0.f;
    g_free[i] += kc;
    return kc;
}

// ---- a new day: the tallies of the old one
const char* dayOver(State& s) {
    const char* say = nullptr;
    s.fullDays = uint8_t(((s.fullDays << 1) | (s.dayFull >= 0.9f ? 1 : 0)) & 0x7F);
    s.emptyRun = s.dayFull < 0.6f ? uint8_t(std::min(9, s.emptyRun + 1)) : uint8_t(0);
    if (s.big && s.emptyRun >= 3) s.big = false, s.lost[2] = "three days without passing 60% full", say = "the stomach has shrunk back: no longer a big eater";
    else if (!s.big && bits(s.fullDays) >= 5) {
        s.big = true, say = "a big eater now: more room, but hungry sooner";
        if (s.light) s.light = false, s.lost[6] = "became a big eater";
    }
    const bool lightDay = s.fresh >= 3 && !s.junk && s.kc >= 1200.f;
    if (lightDay && !s.light) {
        s.light = true, say = "a whole day of eating light: conditioning grows faster";
        if (s.big) s.big = false, s.lost[2] = "started eating light", s.fullDays = 0;
    } else if (!lightDay && s.light) s.light = false, s.lost[6] = s.fresh < 3 ? "a day without three fresh things" : "too little food for it", say = "no longer eating light";
    if (s.known && s.dayMood < 45.f) s.known = false, s.lost[7] = "a whole day in a low mood";
    s.fresh = 0, s.junk = false, s.kc = 0, s.dayFull = 0, s.dayMood = 0, g_dirty = true;
    return say;
}
// once a second. stage: 0-13; places: how many places know them for 15 visits or more; nearKnown: one of those within 60 m
const char* tick(int i, int day, int minuteOfDay, float full, float mood, int stage, bool winded, int places, bool nearKnown) {
    g_i = i, g_minute = day * 1440 + minuteOfDay, g_full[i] = full, g_nearKnown = nearKnown;
    State& s = g_s[i];
    const char* say = nullptr;
    if (!g_on) return say;
    if (s.day < 0) s.day = day;
    if (day < s.day) s.day = day;  // (an older save loaded)
    while (s.day < day) {
        if (const char* d = dayOver(s)) say = d;
        ++s.day;
        if (day - s.day > 7) s.day = day;  // (days slept through count once)
    }
    s.dayFull = std::max(s.dayFull, full), s.dayMood = std::max(s.dayMood, mood);
    if (hearty(s) && (full > 0.95f || winded)) s.heartyUntil = -1, s.lost[5] = full > 0.95f ? "ate past 95% full" : "ran out of breath", g_dirty = true;
    // P8
    const bool all = stage >= 8 && mood >= 60.f && places >= 3;
    if (!s.known && all) s.known = true, say = "known around here: kind words where they know you", g_dirty = true;
    else if (s.known && (stage < 8 || places < 3)) s.known = false, s.lost[7] = stage < 8 ? "lighter than High 1" : "fewer than three places know them", g_dirty = true;
    return say;
}

// ---- kept in perks.ini (0.73.55: and with each save, in progress\slot<N>.ini, the keys after "perk.")
void write(std::ostream& f, const std::string& pre) {
    for (int i = 0; i < 2; ++i) {
        const State& s = g_s[i];
        const std::string p = pre + (i ? "lucia." : "jason.");
        f << p << "day=" << s.day << "\n" << p << "full_days=" << int(s.fullDays) << "\n" << p << "empty_run=" << int(s.emptyRun) << "\n" << p << "big=" << int(s.big) << "\n"
          << p << "light=" << int(s.light) << "\n" << p << "fresh=" << s.fresh << "\n" << p << "junk=" << int(s.junk) << "\n" << p << "kcal=" << s.kc << "\n"
          << p << "day_full=" << s.dayFull << "\n" << p << "day_mood=" << s.dayMood << "\n" << p << "comfort_day=" << s.comfortDay << "\n" << p << "comforts=" << s.comforts << "\n"
          << p << "comfort_fav=" << s.comfortFav << "\n" << p << "hearty_until=" << s.heartyUntil << "\n" << p << "hearty_at=" << s.heartyAt << "\n";
    }
}
void save() {
    if (!g_dirty) return;
    g_dirty = false;
    std::ofstream f(wpath(g_dir + "perks.ini"), std::ios::trunc);
    f << "# Living Large: perks, written by the mod.\n";
    write(f, "");
}
void read(const std::map<std::string, std::string>& kv, const std::string& pre) {
    for (int i = 0; i < 2; ++i) {
        State& s = g_s[i];
        s = State{};
        const std::string p = pre + (i ? "lucia." : "jason.");
        auto num = [&](const char* k, double def, double lo, double hi) {
            const auto it = kv.find(p + k);
            const double v = it == kv.end() ? def : atof(it->second.c_str());
            return std::isfinite(v) ? std::min(hi, std::max(lo, v)) : def;
        };
        s.day = int(num("day", -1, -1, 1e6)), s.fullDays = uint8_t(num("full_days", 0, 0, 127)), s.emptyRun = uint8_t(num("empty_run", 0, 0, 9));
        s.big = num("big", 0, 0, 1) > 0, s.light = num("light", 0, 0, 1) > 0 && !s.big, s.fresh = int(num("fresh", 0, 0, 1000)), s.junk = num("junk", 0, 0, 1) > 0;
        s.kc = float(num("kcal", 0, 0, 1e6)), s.dayFull = float(num("day_full", 0, 0, 3)), s.dayMood = float(num("day_mood", 0, 0, 100));
        s.comfortDay = int(num("comfort_day", -1, -1, 1e6)), s.comforts = int(num("comforts", 0, 0, 3)), s.comfortFav = uint32_t(num("comfort_fav", 0, 0, 4294967295.0));
        s.heartyUntil = int(num("hearty_until", -1, -1, 2e9)), s.heartyAt = int(num("hearty_at", -100000, -100000, 2e9));
    }
}
void load() { read(readIni(g_dir + "perks.ini"), ""); }

// ---- the menu: each perk, for the one played
void txt(int which, char* o, uint32_t n) {
    const State& s = now();
    const char* lost = s.lost[which];
    auto none = [&](const char* how) { lost ? snprintf(o, n, "lost (%s); %s", lost, how) : snprintf(o, n, "%s", how); };
    if (!g_on) return (void)snprintf(o, n, "perks are off");
    switch (which) {
        case 1: return none("every 5th visit where they are known for 30");
        case 2:
            if (s.big) return (void)snprintf(o, n, "yes: 20%% more room, hungry sooner (%d day%s under 60%% full)", s.emptyRun, s.emptyRun == 1 ? "" : "s");
            return (void)(lost ? snprintf(o, n, "lost (%s); 90%% full on %d of the last 7 days, 5 needed", lost, bits(s.fullDays)) : snprintf(o, n, "90%% full on %d of the last 7 days, 5 needed", bits(s.fullDays)));
        case 3:
            if (s.comfortDay == s.day && s.comforts >= 3) return (void)snprintf(o, n, "used up today");
            return (void)snprintf(o, n, s.comfortDay == s.day && s.comforts ? "%d of 3 today; the favourite under mood 40" : "the favourite under mood 40", s.comforts);
        case 4: {
            const double t = g_now;
            if (t < s.rushUntil) return (void)snprintf(o, n, "a rush: %.0f s", s.rushUntil - t);
            if (t < s.slumpUntil) return (void)snprintf(o, n, "a slump: %.0f s", s.slumpUntil - t);
            if (t < s.nextRush) return (void)snprintf(o, n, "again in %.0f s", s.nextRush - t);
            return (void)snprintf(o, n, "ready: something sweet or fizzy, 150 kcal or more");
        }
        case 5:
            if (hearty(s)) return (void)snprintf(o, n, "yes: %d game minutes left", s.heartyUntil - g_minute);
            if (g_minute - s.heartyAt < 360) return (void)snprintf(o, n, "%sagain in %d game minutes", lost ? "lost: " : "", 360 - (g_minute - s.heartyAt));
            return none("a meat meal of 600 kcal or more, ending 60 to 95% full");
        case 6:
            if (s.light) return (void)snprintf(o, n, s.junk ? "yes" : "yes; today %d fresh so far", s.fresh);
            if (s.junk) return none("not today: something fried, sweet or fizzy");
            return (void)(lost ? snprintf(o, n, "lost (%s); today %d of 3 fresh, %.0f of 1200 kcal", lost, s.fresh, s.kc) : snprintf(o, n, "today %d of 3 fresh, %.0f of 1200 kcal", s.fresh, s.kc));
        case 7:
            if (s.known) return (void)snprintf(o, n, g_nearKnown ? "yes, and they know you here" : "yes; more jokes away from your places");
            return none("High 1 or more, mood 60 or more, 15 visits at three places");
    }
}
}  // namespace perk
